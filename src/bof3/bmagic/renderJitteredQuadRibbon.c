#include "bof3/bof3.h"
#include "gpu/prim.h"

extern int rand(void);

/* Scratchpad work-record pointer cell at 0x1F800044. The original re-reads the
 * cell with its own lui/lw pair at every use, so the cell is bound by name and
 * read once per consumer, as in the exact bmagic sibling
 * renderFanTintedJittered. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad scalar cells of the band builder. The original reaches every one
 * of them through its own %hi/%lo pair per access, the form it uses for a named
 * fixed address that no source variable holds, so each is a separate named row
 * here. The thickness pair at 0x1F80000A and 0x1F80000C and the band block at
 * 0x1F800024 are the two exceptions: the original keeps one register base per
 * group and addresses those cells as offsets of it. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 scratchpadParamState; /* @source 0x1F800002 @kind data */
extern u16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern u16 scratchpadExtentState; /* @source 0x1F800006 @kind data */
extern u16 scratchpadCentreYState; /* @source 0x1F80000C @kind data */
extern u16 scratchpadEdgeYState; /* @source 0x1F800016 @kind data */
extern u16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern u16 scratchpadMidYState; /* @source 0x1F80001E @kind data */
extern u16 scratchpadBandYState; /* @source 0x1F800026 @kind data */
extern u16 scratchpadFarYState; /* @source 0x1F80002E @kind data */

/* Scratchpad vertex quad at 0x1F800014 and its third vertex at 0x1F800024: the
 * four SVECTOR inputs of RotTransPers4. Each address is materialised from its
 * own %hi/%lo pair at every projection, except 0x1F800024, which is the band
 * base the original keeps live in a register. */
extern u16 scratchpadVectors; /* @source 0x1F800014 @kind data */
extern u16 D_1F80001C; /* @source 0x1F80001C @kind data */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */
extern u16 scratchpadFarXState; /* @source 0x1F80002C @kind data */

/* Shared grid-cell primitive linker: it resolves the record cell word pair,
 * links a primitive at g_PrimCursor with the given kind and advances the
 * cursor by the given size class, which is why this body links a 0xC-byte
 * packet once and then one 0x24-byte POLY_G4 packet per quad. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared phase sampler: it returns the sample of a 12-bit phase in the same
 * fixed-point scale as the `>> 12` products below. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* Shared graphic-type query used for the draw-mode tpage argument. */
s32 GetGraphType(void);

/* @source 0x801EF5C4
 * @behavior Battle-magic drawing step reached from the overlay dispatcher, it
 *           takes the thickness in baseThickness, the base vertical position in baseY
 *           and the vertical jitter mask in jitterMask. It seeds the scratchpad
 *           scalar block: the vertical cell 0x1F800000 with baseY, the phase
 *           cell 0x1F800002 with the low nibble of work byte 0x0B shifted left
 *           eight, the colour cells 0x1F800004 and 0x1F800006 with fifteen and
 *           two times work byte 0x0A, and the thickness cell 0x1F80000C with
 *           baseThickness minus the low two bits of rand. It then samples the seed
 *           phase through mathSineFixed, clears 0x1F800018 and stores the
 *           product with the vertical cell shifted right twelve into
 *           0x1F800016 as the first band top, picks the draw-mode tpage
 *           argument 0xA5 when GetGraphType returns 1 or 2 and 0x35 otherwise,
 *           and links the 0xC-byte draw-mode packet at the record words 0x34
 *           and 0x38 with kind 2. Seventeen bands follow: each advances the
 *           phase by the band index, re-seeds the vertical cell from baseY plus
 *           or minus a random fraction of jitterMask, moves the previous thickness
 *           into 0x1F80000A, seeds the new thickness from baseThickness minus the low
 *           two bits of rand, builds the four-vertex scratchpad quad from the
 *           previous band top and the previous thickness with the far edge at
 *           the running depth, projects it with RotTransPers4 and links one
 *           0x24-byte POLY_G4 packet, then emits three more packets from the
 *           same quad after shifting the four band tops by the new and previous
 *           thickness, shifting them up by twice and three times and then by
 *           one and two times, and finally lowers the top by three thicknesses
 *           and the running depth by 0x40. Vertex colours are the thick-rim
 *           shades fifteen and two times work byte 0x0A. The third quad
 *           reverses the first quad's gradient. The second and fourth quads
 *           use RGB (1, 1, 1) on opposite edges, and the first band uses
 *           that value for the two trailing vertices of every quad.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderJitteredQuadRibbon(
    s16 baseThickness, s16 baseY, s16 jitterMask) {
  u16 *phase;
  u16 *widths;
  u16 *band;
  u16 *top;
  u16 *vertical;
  POLY_G4 *prim;
  s32 tpage;
  s32 firstBand;
  u8 shade;
  s32 bandIndex;
  s32 bandZ;
  s32 sample;
  u16 previousTop;
  u16 previousDepth;
  s32 farY;
  s32 nearY;
  s16 width;
  s16 nearWidth;
  s16 farWidth;
  u16 nextWidth;
  u16 previousWidth;
  long depth;
  long flag;
  long *depthOut;
  long *flagOut;

  vertical = &scratchpadTypeFlagsTable;
  *vertical = baseY;
  scratchpadParamState = (g_battle_work[0xB] & 0xF) << 8;
  scratchpadAngleState = g_battle_work[0xA] * 15;
  scratchpadExtentState = g_battle_work[0xA] * 2;
  scratchpadCentreYState = baseThickness - (rand() & 3);
  sample = mathSineFixed(*(s16 *)&scratchpadParamState);
  scratchpadEdgeZState = 0;
  scratchpadEdgeYState = (sample * *(s16 *)vertical) >> 12;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0xA5;
  } else {
    tpage = 0x35;
  }

  firstBand = 1;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                FIELD_REF(s32, g_battle_work, 0x38u), 2, 0xC);

  bandIndex = firstBand;
  phase = &scratchpadParamState;
  widths = phase + 4;
  band = &D_1F800024;
  top = band - 7;
  bandZ = -0x40;
  do {
    *phase = ((g_battle_work[0xB] + bandIndex) & 0xF) << 8;
    if (rand() & 1) {
      scratchpadTypeFlagsTable = baseY + (rand() & jitterMask);
    } else {
      scratchpadTypeFlagsTable = baseY - (rand() & jitterMask);
    }
    widths[0] = widths[1];
    widths[1] = baseThickness - (rand() & 3);
    previousTop = band[-7];
    previousDepth = band[-6];
    band[1] = previousTop;
    band[0] = 0;
    band[4] = 0;
    band[-8] = 0;
    band[2] = previousDepth;
    band[5] = previousTop - widths[0];
    band[6] = previousDepth;

    sample = mathSineFixed(*(s16 *)(widths - 4));
    prim = (POLY_G4 *)g_PrimCursor;
    band[-6] = bandZ;
    band[-4] = 0;
    band[-2] = bandZ;
    band[-7] = (sample * *(s16 *)(widths - 5)) >> 12;
    band[-3] = band[-7] - widths[1];
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = widths[-3];
    prim->g0 = widths[-3];
    prim->b0 = widths[-3];
    prim->r1 = widths[-2];
    prim->g1 = widths[-2];
    prim->b1 = widths[-3];
    prim->r2 = widths[-3];
    prim->g2 = widths[-3];
    prim->b2 = widths[-3];
    prim->r3 = widths[-2];
    prim->g3 = widths[-2];
    prim->b3 = widths[-3];
    if (bandIndex == firstBand) {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = 1;
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = 1;
    }

    depthOut = &depth;
    flagOut = &flag;
    RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&D_1F80001C,
                  (SVECTOR *)band, (SVECTOR *)&scratchpadFarXState,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, depthOut, flagOut);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    prim = (POLY_G4 *)g_PrimCursor;
    nearY = top[0];
    nextWidth = widths[1];
    top[0] = nearY - nextWidth;
    scratchpadMidYState = scratchpadMidYState - (s16)nextWidth * 2;
    farY = scratchpadBandYState;
    previousWidth = widths[0];
    scratchpadBandYState = farY - previousWidth;
    scratchpadFarYState = scratchpadFarYState - (s16)previousWidth * 2;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = widths[-2];
    prim->g0 = widths[-2];
    prim->b0 = widths[-3];
    shade = 1;
    prim->r1 = shade;
    prim->g1 = shade;
    prim->b1 = shade;
    prim->r2 = widths[-2];
    prim->g2 = widths[-2];
    prim->b2 = widths[-3];
    prim->r3 = shade;
    prim->g3 = shade;
    prim->b3 = shade;
    if (bandIndex == firstBand) {
      prim->r2 = shade;
      prim->g2 = shade;
      prim->b2 = shade;
      prim->r3 = shade;
      prim->g3 = shade;
      prim->b3 = shade;
    }

    depthOut = &depth;
    flagOut = &flag;
    RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&D_1F80001C,
                  (SVECTOR *)band, (SVECTOR *)&scratchpadFarXState,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, depthOut, flagOut);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    prim = (POLY_G4 *)g_PrimCursor;
    width = *(s16 *)&scratchpadCentreYState;
    top[0] = top[0] + width * 2;
    scratchpadMidYState = scratchpadMidYState + width * 3;
    width = *(s16 *)widths;
    scratchpadBandYState = scratchpadBandYState + width * 2;
    scratchpadFarYState = scratchpadFarYState + width * 3;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = widths[-2];
    prim->g0 = widths[-2];
    prim->b0 = widths[-3];
    prim->r1 = widths[-3];
    prim->g1 = widths[-3];
    prim->b1 = widths[-3];
    prim->r2 = widths[-2];
    prim->g2 = widths[-2];
    prim->b2 = widths[-3];
    prim->r3 = widths[-3];
    prim->g3 = widths[-3];
    prim->b3 = widths[-3];
    if (bandIndex == firstBand) {
      prim->r2 = shade;
      prim->g2 = shade;
      prim->b2 = shade;
      prim->r3 = shade;
      prim->g3 = shade;
      prim->b3 = shade;
    }

    depthOut = &depth;
    flagOut = &flag;
    RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&D_1F80001C,
                  (SVECTOR *)band, (SVECTOR *)&scratchpadFarXState,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, depthOut, flagOut);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    prim = (POLY_G4 *)g_PrimCursor;
    nearWidth = *(s16 *)&scratchpadCentreYState;
    top[0] = top[0] + nearWidth * 2;
    scratchpadMidYState = scratchpadMidYState + nearWidth;
    farWidth = *(s16 *)widths;
    scratchpadBandYState = scratchpadBandYState + farWidth * 2;
    scratchpadFarYState = scratchpadFarYState + farWidth;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = shade;
    prim->g0 = shade;
    prim->b0 = shade;
    prim->r1 = widths[-2];
    prim->g1 = widths[-2];
    prim->b1 = widths[-3];
    prim->r2 = shade;
    prim->g2 = shade;
    prim->b2 = shade;
    prim->r3 = widths[-2];
    prim->g3 = widths[-2];
    prim->b3 = widths[-3];
    if (bandIndex == firstBand) {
      prim->r2 = shade;
      prim->g2 = shade;
      prim->b2 = shade;
      prim->r3 = shade;
      prim->g3 = shade;
      prim->b3 = shade;
    }

    depthOut = &depth;
    flagOut = &flag;
    RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&D_1F80001C,
                  (SVECTOR *)band, (SVECTOR *)&scratchpadFarXState,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, depthOut, flagOut);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    bandZ -= 0x40;
    bandIndex++;
    top[0] = top[0] - *(s16 *)&scratchpadCentreYState * 3;
  } while (bandIndex < 0x12);
}
