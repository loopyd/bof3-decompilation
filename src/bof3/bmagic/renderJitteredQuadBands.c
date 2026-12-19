#include "bof3/bof3.h"
#include "gpu/prim.h"
#include <stdlib.h>

/* Scratchpad work-record pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-reads the cell with its own lui/lw pair at
 * every use, so the accesses below read it by name instead of holding one
 * address across a call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad word block the band builder seeds and reads back. The original
 * stores every cell as a word: the absolute-constant form for the first fill
 * and one saved base at 0x1F800004 with -4, 0, +4 and +8 offsets inside the
 * loop, so the four cells are bound by name and reached through `cell`. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s32 scratchpadWidthState; /* @source 0x1F800008 @kind data */
extern s32 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

/* Scratchpad halfword cells of the band block. The original keeps one saved
 * base at 0x1F800024 and addresses every cell as a displacement of it, so the
 * block is bound at its middle cell and read through `band`. */
extern u16 scratchpadEdgeYState; /* @source 0x1F800016 @kind data */
extern u16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern u16 scratchpadMidYState; /* @source 0x1F80001E @kind data */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */
extern u16 scratchpadBandYState; /* @source 0x1F800026 @kind data */
extern u16 scratchpadFarYState; /* @source 0x1F80002E @kind data */

/* Shared phase sampler: it returns the sample of a 12-bit phase in the same
 * fixed-point scale as the `>> 12` products below. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */

/* Shared grid-cell primitive linker: it resolves the record cell word pair,
 * links a primitive at g_PrimCursor with the given kind and advances the
 * cursor by the given size class, which is why this body links a 0xC-byte
 * packet once and then one 0x24-byte POLY_G4 packet per quad. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared graphic-type query used for the draw-mode texture page argument. */
s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* @source 0x801EF23C
 * @behavior Jittered quad ribbon step of this overlay's magic effect. It takes
 *           the vertical offset arg0, the base vertical position arg1 and the
 *           vertical jitter mask arg2. It seeds the scratchpad word block:
 *           0x1F800000 with arg1 halved as a signed halfword, 0x1F800004 with
 *           the low nibble of record byte 0xB shifted left eight, 0x1F800008
 *           with record byte 0xA shifted left three and 0x1F80000C with record
 *           byte 0xA times thirteen; it samples 0x801782FC at the phase cell,
 *           clears the halfword at 0x1F800018 and stores the product with the
 *           halved base shifted right twelve at 0x1F800016. It selects the
 *           0xA5 texture page when GetGraphType returns 1 or 2 and 0x35
 *           otherwise, and links one 0xC-byte draw-mode packet at the record
 *           word pair 0x34 and 0x38.
 *
 *           Twenty-three bands follow. Each advances the phase cell by the
 *           band index, re-seeds the radius cell 0x1F800000 from arg1 plus or
 *           minus a random fraction of arg2, copies the previous band top and
 *           depth into the second shape vertex pair with the far edge lowered
 *           by arg0, writes the running depth into the first shape vertex pair
 *           and the new sampled top lowered by arg0 into its far edge, then
 *           projects the four scratchpad vectors at 0x1F800014 with
 *           RotTransPers4 into a 0x24-byte POLY_G4 and links it. It then emits
 *           three more 0x24-byte quads from the same shape after lowering the
 *           four band tops by arg0, raising them by twice arg0 and by arg0
 *           again, lowers the first band top by twice arg0 and the running
 *           depth by 0x30. Vertex colours are record byte 0xA shifted left
 *           three, record byte 0xA times thirteen and one, and on the first
 *           band the two trailing vertices of every quad are all ones. Returns
 *           nothing.
 * @status partial
 * @match 99.58
 * @residual Two loop preheader constant loads sit one schedule slot from the
 *           original: this build materialises the constant one after the
 *           loop-invariant base conversion load and the running depth before
 *           the shape cell base, where the original materialises the constant
 *           one in the head block and the running depth in that conversion
 *           load delay slot. The remaining 472 instructions, the 1896-byte
 *           size and every access, colour block and projection match exactly.
 */
void renderJitteredQuadBands(s16 arg0, s16 arg1, s16 arg2) {
  s32 *vertical;
  s32 *cell;
  s32 *pair;
  u16 *band;
  SVECTOR *shape;
  POLY_G4 *prim;
  s32 tpage;
  s32 i;
  s32 z;
  s32 sample;
  u16 old_top;
  u16 old_depth;
  s16 mask;
  long depth;
  long flag;

  vertical = &scratchpadTypeFlagsTable;
  *vertical = arg1 / 2;
  scratchpadAngleState = (g_battle_work[0xB] & 0xF) << 8;
  scratchpadWidthState = g_battle_work[0xA] << 3;
  scratchpadCentreYState = g_battle_work[0xA] * 13;
  sample = mathSineFixed(scratchpadAngleState);
  scratchpadEdgeZState = 0;
  scratchpadEdgeYState = (sample * *vertical) >> 12;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0xA5;
  } else {
    tpage = 0x35;
  }

  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  i = 1;
  band = &D_1F800024;
  shape = (SVECTOR *)(band - 8);
  cell = &scratchpadAngleState;
  linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                FIELD_REF(s32, g_battle_work, 0x38u), 2, 0xC);
  z = -0x30;
  pair = cell + 2;

  do {
    cell[0] = (s32)((s32)(((g_battle_work[0xB]) + i) & 0x0f) << 8);
    if (rand() & 1) {
      sample = rand();
      mask = arg2;
      cell[-1] = arg1 + (sample & mask);
    } else {
      sample = rand();
      mask = arg2;
      cell[-1] = arg1 - (sample & mask);
    }
    old_top = band[-7];
    old_depth = band[-6];
    band[1] = old_top;
    band[0] = 0;
    band[4] = 0;
    band[-8] = 0;
    band[2] = old_depth;
    band[5] = old_top - arg0;
    band[6] = old_depth;

    sample = mathSineFixed(cell[0]);
    prim = (POLY_G4 *)g_PrimCursor;
    band[-6] = z;
    band[-4] = 0;
    band[-2] = z;
    band[-7] = (sample * cell[-1]) >> 12;
    band[-3] = band[-7] - arg0;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = cell[1];
    prim->g0 = cell[1];
    prim->b0 = cell[1];
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = cell[2];
    if (i == 1) {
      prim->r2 = i;
      prim->g2 = i;
      prim->b2 = i;
      prim->r3 = i;
      prim->g3 = i;
      prim->b3 = i;
    } else {
      prim->r2 = cell[1];
      prim->g2 = cell[1];
      prim->b2 = cell[1];
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = cell[2];
    }

    RotTransPers4(shape, shape + 1, shape + 2, shape + 3,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, &depth, &flag);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    prim = (POLY_G4 *)g_PrimCursor;
    scratchpadEdgeYState = scratchpadEdgeYState - arg0;
    scratchpadMidYState = scratchpadMidYState - arg0;
    scratchpadBandYState = scratchpadBandYState - arg0;
    scratchpadFarYState = scratchpadFarYState - arg0;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = 1;
    prim->g0 = 1;
    prim->b0 = pair[0];
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = 1;
    if (i == 1) {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = 1;
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = 1;
    } else {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = pair[0];
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = 1;
    }

    RotTransPers4(shape, shape + 1, shape + 2, shape + 3,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, &depth, &flag);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    prim = (POLY_G4 *)g_PrimCursor;
    scratchpadEdgeYState = scratchpadEdgeYState + arg0 * 2;
    scratchpadMidYState = scratchpadMidYState + arg0 * 2;
    scratchpadBandYState = scratchpadBandYState + arg0 * 2;
    scratchpadFarYState = scratchpadFarYState + arg0 * 2;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = 1;
    prim->g0 = 1;
    prim->b0 = pair[0];
    prim->r1 = pair[-1];
    prim->g1 = pair[-1];
    prim->b1 = pair[-1];
    if (i == 1) {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = 1;
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = 1;
    } else {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = pair[0];
      prim->r3 = pair[-1];
      prim->g3 = pair[-1];
      prim->b3 = pair[-1];
    }

    RotTransPers4(shape, shape + 1, shape + 2, shape + 3,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, &depth, &flag);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);

    prim = (POLY_G4 *)g_PrimCursor;
    scratchpadEdgeYState = scratchpadEdgeYState + arg0;
    scratchpadMidYState = scratchpadMidYState + arg0;
    scratchpadBandYState = scratchpadBandYState + arg0;
    scratchpadFarYState = scratchpadFarYState + arg0;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    prim->r0 = 1;
    prim->g0 = 1;
    prim->b0 = 1;
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = pair[0];
    if (i == 1) {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = 1;
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = 1;
    } else {
      prim->r2 = 1;
      prim->g2 = 1;
      prim->b2 = 1;
      prim->r3 = 1;
      prim->g3 = 1;
      prim->b3 = pair[0];
    }

    RotTransPers4(shape, shape + 1, shape + 2, shape + 3,
                  (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                  (long *)&prim->x3, &depth, &flag);
    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x24);
    z -= 0x30;
    i++;
    scratchpadEdgeYState = scratchpadEdgeYState - arg0 * 2;
  } while (i < 0x18);
}
