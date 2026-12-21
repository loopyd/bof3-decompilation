#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map. The original reads it before the frame for the two tint bytes and the
 * first radius, reloads it after the two rotator calls for the second radius,
 * reloads it after rand for the phase byte, and reloads it inside every pass
 * for the two screen words. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius and profile cells. The seeding writes each through its
 * literal address and re-reads the two radius cells for the four vertex
 * seeds; the pass loop reaches 0x1F800002 and 0x1F800004 as the seventh and
 * sixth halfwords below the phase pointer. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s16 scratchpadParamState; /* @source 0x1F800002 @kind data */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern u16 scratchpadExtentState; /* @source 0x1F800006 @kind data */
extern u16 scratchpadWidthState; /* @source 0x1F800008 @kind data */

/* Tint pair. 0x1F80000A takes the signed work byte 0x5E times twelve and is
 * the base of two biased pointers: the phase block and, through the tint
 * pointer, the two colour lanes. 0x1F80000C takes the signed work byte 0x5E
 * shifted left three and is the second lane the colour stores read. */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */
extern u16 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

/* Phase cell of the pass loop, reached through the pointer four bytes above
 * the tint cell. Its low nibble counter shifted left eight is stored here and
 * re-read as a signed halfword by the remaining rotator calls of each pass. */
extern s16 D_1F80000E; /* @source 0x1F80000E @kind data */

/* Scratchpad quad block at 0x1F800014. The second vertex x is primed through
 * the anchor 0x1F80001C and the remaining primed halfwords through their own
 * literal addresses, then the pass loop rolls the second and fourth vertices
 * into the first and third. */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern s16 D_1F80001C; /* @source 0x1F80001C @kind data */
extern s16 scratchpadMidYState; /* @source 0x1F80001E @kind data */
extern s16 D_1F800020; /* @source 0x1F800020 @kind data */
extern s16 D_1F800028; /* @source 0x1F800028 @kind data */
extern s16 scratchpadFarXState; /* @source 0x1F80002C @kind data */
extern s16 scratchpadFarYState; /* @source 0x1F80002E @kind data */
extern s16 D_1F800030; /* @source 0x1F800030 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit turn in the fixed-point scale the `>> 12` products below
 * divide out. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared graphic-type query feeding the draw-mode texture-page argument. */
s32 GetGraphType(void);

/* Shared primitive linker at 0x80155A08: it resolves the screen cell from the
 * given pair, links the primitive the shared cursor holds with the given
 * output list and advances the cursor by the given size. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F0648
 * @behavior Sixteen-step translucent Gouraud quad ring of the overlay work
 *           object published at the scratchpad pointer cell 0x1F800044,
 *           called with no arguments by the step gate at 0x801EFE00. It stores
 *           the signed work byte 0x5E times twelve as the halfword 0x1F80000A
 *           and shifted left three as 0x1F80000C, seeds the radius cell
 *           0x1F800000 with work byte 9 shifted left four, computes
 *           0x1F800004 and 0x1F800008 from the sine and cosine of the quarter
 *           turn 0x400 times that radius shifted right twelve, and overwrites
 *           0x1F800000 with work byte 9 times eighteen. The phase cell
 *           0x1F80000E takes the signed work byte 0x5F plus rand masked to two
 *           bits shifted left five, and 0x1F800002 and 0x1F800006 take the
 *           sine and cosine of that phase times the radius shifted right
 *           twelve. The four scratchpad vertices at 0x1F800014 are primed
 *           from the sine and cosine of phase zero times the two radius cells,
 *           and the two cosine cells are copied into all four z halfwords.
 *
 *           Each of sixteen passes publishes the four-bit masked counter
 *           shifted left eight at 0x1F80000E, rolls the second vertex into the
 *           first and the fourth into the third, and rebuilds those two
 *           vertices from independent sine and cosine samples of the phase
 *           times the two radius cells. The quad origin is the fourth vertex x
 *           shifted left nine plus work word 0x34 and its y shifted left nine
 *           plus work word 0x38.
 *
 *           The draw-mode texture-page argument is 0xA5 when GetGraphType
 *           answers 1 or 2 and 0x35 otherwise; SetDrawMode takes dfe 0, dtd 1
 *           and a null RECT, the helper at 0x80155A08 links the 0xC-byte
 *           packet and later the 0x24-byte Gouraud quad into output list 1,
 *           SetPolyG4 stamps the cursor primitive, SetSemiTrans marks it with
 *           a constant one, RotTransPers4 projects the four vertices into the
 *           packet pairs at 0x08 through 0x20, the first two vertices take one
 *           in every colour channel and the last two take the low bytes of
 *           0x1F80000A and 0x1F80000C in the order 0x1F80000A, 0x1F80000C,
 *           0x1F80000A. Frame 0x58 keeps $ra and all eight $s registers; it
 *           takes no arguments, returns nothing and writes nothing outside
 *           the scratchpad and the primitives it emits.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGouraudTintRing(
    void) {
  POLY_G4 *prim;
  u16 *tint_cell;
  u16 *colors;
  u16 *colors2;
  SVECTOR *shape;
  SVECTOR *mid;
  s16 *ring;
  long depth;
  long flag;
  s32 tpage;
  s32 phase;
  s32 x;
  s32 y;
  u8 i;

  tint_cell = (u16 *)&scratchpadCentreXState;
  *tint_cell = (s8)g_battle_work[0x5E] * 12;
  scratchpadCentreYState = (s8)g_battle_work[0x5E] * 8;
  scratchpadTypeFlagsTable = g_battle_work[9] << 4;
  i = 1;
  scratchpadAngleState = (mathSineFixed(0x400) * scratchpadTypeFlagsTable) >> 12;
  scratchpadWidthState = (mathCosineFixed(0x400) * scratchpadTypeFlagsTable) >> 12;
  scratchpadTypeFlagsTable = g_battle_work[9] * 18;
  phase = ((s8)g_battle_work[0x5F] + (rand() & 3)) << 5;
  D_1F80000E = phase;
  scratchpadParamState = (mathSineFixed(D_1F80000E) * scratchpadTypeFlagsTable) >> 12;
  scratchpadExtentState = (mathCosineFixed(D_1F80000E) * scratchpadTypeFlagsTable) >> 12;
  ring = (s16 *)(tint_cell + 2);

  mid = (SVECTOR *)&D_1F80001C;
  mid->vx = (mathSineFixed(0) * scratchpadParamState) >> 12;
  scratchpadMidYState = (mathCosineFixed(0) * scratchpadParamState) >> 12;
  D_1F800020 = scratchpadEdgeZState = scratchpadExtentState;
  scratchpadFarXState = (mathSineFixed(0) * scratchpadAngleState) >> 12;
  scratchpadFarYState = (mathCosineFixed(0) * scratchpadAngleState) >> 12;
  D_1F800030 = D_1F800028 = scratchpadWidthState;

  shape = mid - 1;
  do {
    ring[0] = (i & 0xF) << 8;
    shape[0].vx = shape[1].vx;
    shape[0].vy = shape[1].vy;
    shape[1].vx = (mathSineFixed((i & 0xF) << 8) * ring[-6]) >> 12;
    shape[1].vy = (mathCosineFixed(ring[0]) * ring[-6]) >> 12;
    shape[2].vx = shape[3].vx;
    shape[2].vy = shape[3].vy;
    shape[3].vx = (mathSineFixed(ring[0]) * ring[-5]) >> 12;
    shape[3].vy = (mathCosineFixed(ring[0]) * ring[-5]) >> 12;
    x = ((s32)shape[3].vx << 9) + FIELD_REF(s32, g_battle_work, 0x34);
    y = ((s32)shape[3].vy << 9) + FIELD_REF(s32, g_battle_work, 0x38);
    if (GetGraphType() == 1 || GetGraphType() == 2) {
      tpage = 0xA5;
    } else {
      tpage = 0x35;
    }
    SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
    linkGridPrimitive(x, y, 1, 0xC);
    prim = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    colors = (u16 *)&scratchpadCentreXState;
    colors2 = colors + 1;
    RotTransPers4(shape, shape + 1, shape + 2, shape + 3, (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, (long *)&prim->x3,
                  &depth, &flag);
    prim->r0 = 1;
    prim->g0 = 1;
    prim->b0 = 1;
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = 1;
    prim->r2 = (u8)colors[0];
    prim->g2 = (u8)colors2[0];
    prim->b2 = (u8)colors[0];
    prim->r3 = (u8)colors[0];
    prim->g3 = (u8)colors2[0];
    prim->b3 = (u8)colors[0];
    linkGridPrimitive(x, y, 1, 0x24);
    i++;
  } while (i < 0x11);
}
