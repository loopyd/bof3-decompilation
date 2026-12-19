#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The body loads it once for the tint and radii and
 * again inside each longitude step for the two translation words. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad ring cells at 0x1F800000. 0x1F800000 is the ripple radius, work
 * byte 0xA shifted left four; 0x1F800002 is the band radius, work byte 9
 * shifted left four and dropping by 0x40 per band; 0x1F800004 keeps the
 * previous band radius and 0x1F800006 the current longitude phase. The three
 * halfwords at 0x1F800008, 0x1F80000A and 0x1F80000C hold the grey tint, work
 * byte 0x5D shifted left three, one per colour lane. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s16 scratchpadParamState; /* @source 0x1F800002 @kind data */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s16 scratchpadExtentState; /* @source 0x1F800006 @kind data */
extern u16 scratchpadWidthState; /* @source 0x1F800008 @kind data */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */
extern u16 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

/* Scratchpad depth cell 0x1F800020, the anchor this body forms into a
 * register: the four projected vectors at 0x1F800014 start six halfwords
 * before it and the last vector starts six halfwords after it. */
extern u16 D_1F800020; /* @source 0x1F800020 @kind data */

/* Two per-band texture coordinate tables in the overlay image at 0x801EF77F
 * and 0x801EF787, indexed by the band number 1 through 8. */
extern u8 D_801EF77F[]; /* @source 0x801EF77F @kind data */
extern u8 D_801EF787[]; /* @source 0x801EF787 @kind data */

/* Shared phase rotators of the main executable: 0x801782FC feeds every x
 * halfword and 0x801783C8 every y halfword, in the fixed-point scale the
 * shift-right-twelve products divide out. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared main-executable coordinate setup helper: this body calls it with the
 * selected origin x and y, kind 1 and packet sizes 0xC and 0x28. */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */

/* Shared graphic-type query feeding the draw-mode texture-page argument. */
s32 GetGraphType(void);

/* @source 0x801EF250
 * @behavior Draws eight ring bands of 32 semi-transparent textured quads each.
 *           It seeds the scratchpad tint lanes at 0x1F800008/0A/0C from signed
 *           work byte 0x5D shifted left three through the pointer cell at
 *           0x1F800044, publishes work byte 0xA shifted left four at
 *           0x1F800000 and work byte 9 shifted left four at 0x1F800002, and
 *           sets the depth cell 0x1F800020 to the negated phase-zero x sample
 *           times the ripple radius. Each of the eight bands copies the band
 *           radius into 0x1F800004, drops 0x1F800002 by 0x40, samples both
 *           phase-zero rotators into the first and last vectors at
 *           0x1F800014 and 0x1F80002C, copies the previous depth 0x1F800020
 *           into the depths of the second and third vectors, and writes the
 *           negated band-phase x sample times the ripple radius into the
 *           depths of the first and second vectors. Each of the 32 longitude
 *           steps per band publishes the phase into 0x1F800006, copies the
 *           previous longitude into the first vector and the previous rim into
 *           the third, samples both rotators at the phase against the band
 *           radius into the second vector and against the previous radius into
 *           the fourth, forms the quad origin as the fourth vector times 512
 *           plus work words 0x34 and 0x38, selects draw page 0x2A5 for graph
 *           types 1 and 2 and 0xB5 otherwise, arms SetDrawMode on the shared
 *           primitive cursor at 0x8014598C with dfe 0 and dtd 1, calls
 *           linkGridPrimitive with kind 1 and size 0xC, stamps a POLY_FT4 through
 *           SetPolyFT4, sets semi-transparency with a fixed 1, writes
 *           GetTPage(1, 1, 0x340, 0x100) and GetClut(0, 0x1FA), writes texture
 *           coordinates from the two band tables at 0x801EF77F and 0x801EF787
 *           offset by the quad column and step parity, copies the three tint
 *           lanes into the primitive red, green and blue bytes, projects the
 *           four vectors into x0 to x3 through RotTransPers4, and calls
 *           linkGridPrimitive with kind 1 and size 0x28. Takes no arguments and
 *           returns nothing; the 0x60-byte frame keeps $ra, $fp and $s0 to $s7,
 *           with the two projection outputs at 0x28 and 0x2C and the band
 *           counter at 0x30.
 * @status partial
 * @match 94.39
 * @residual 286/303 instructions; 1212->1200 bytes. The signed division
 *           reassignment keeps the original a0 dividend and v1 copy, but the
 *           first difference at +0x32c is the parity mask placed after the
 *           branch rather than before it, with the quotient and parity taking
 *           a0/v1 where the original has v0/a1 and scheduling the
 *           texture-coordinate stores and RotTransPers4 argument setup early.
 *           Compiler and flags remain unchanged.
 */
void renderTexturedQuadBands(void) {
  POLY_FT4 *prim;
  SVECTOR *shape;
  SVECTOR *rim;
  SVECTOR *third;
  u16 *depth;
  s16 *tint;
  s16 *prev;
  s16 *phase;
  u8 *work;
  u8 row;
  u8 band;
  u8 i;
  s32 tpage;
  s16 u;
  s32 quarter;
  s32 x;
  s32 y;
  u16 vx;
  u16 vy;
  u16 next_vx;
  u16 next_vy;
  long p;
  long flag;

  work = g_battle_work;
  tint = (s16 *)&scratchpadWidthState;
  tint[0] = (s8)work[0x5D] * 8;
  scratchpadCentreXState = (s8)work[0x5D] * 8;
  scratchpadCentreYState = (s8)work[0x5D] * 8;
  scratchpadTypeFlagsTable = work[0xA] << 4;
  scratchpadParamState = work[9] << 4;
  depth = &D_1F800020;
  *depth = -((mathSineFixed(0) * scratchpadTypeFlagsTable) >> 12);
  row = 1;
  prev = tint - 2;
  phase = tint - 1;
  rim = (SVECTOR *)(depth + 6);
  shape = (SVECTOR *)(depth - 6);
  do {
    prev[0] = *(u16 *)(prev - 1);
    prev[-1] = prev[0] - 0x40;
    third = rim;
    third[0].vx = (mathSineFixed(0) * prev[0]) >> 12;
    third[0].vy = (mathCosineFixed(0) * prev[0]) >> 12;
    third[0].vz = third[-1].vz = ((u16 *)third)[-6];
    third[-2].vx = (mathSineFixed(0) * prev[-1]) >> 12;
    third[-2].vy = (mathCosineFixed(0) * prev[-1]) >> 12;
    third[-2].vz = third[-3].vz =
        -((mathSineFixed(row << 8) * prev[-2]) >> 12);
    i = 1;
    band = row;
    do {
      phase[0] = (i & 0x1F) << 7;
      vx = shape[1].vx;
      vy = shape[1].vy;
      shape[0].vx = vx;
      shape[0].vy = vy;
      shape[1].vx = (mathSineFixed((i & 0x1F) << 7) * phase[-2]) >> 12;
      shape[1].vy = (mathCosineFixed(phase[0]) * phase[-2]) >> 12;
      next_vx = shape[3].vx;
      next_vy = shape[3].vy;
      shape[2].vx = next_vx;
      shape[2].vy = next_vy;
      shape[3].vx = (mathSineFixed(phase[0]) * phase[-1]) >> 12;
      shape[3].vy = (mathCosineFixed(phase[0]) * phase[-1]) >> 12;
      x = (shape[3].vx << 9) + *(s32 *)(g_battle_work + 0x34);
      y = (shape[3].vy << 9) + *(s32 *)(g_battle_work + 0x38);
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x2A5;
      } else {
        tpage = 0xB5;
      }
      SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
      linkGridPrimitive(x, y, 1, 0xC);
      prim = (POLY_FT4 *)g_PrimCursor;
      SetPolyFT4(prim);
      SetSemiTrans(prim, 1);
      prim->tpage = GetTPage(1, 1, 0x340, 0x100);
      prim->clut = GetClut(0, 0x1FA);
      quarter = band - 1;
      quarter = quarter / 4;
      u = ((i & 1) + (quarter << 1)) << 6;
      prim->u0 = u;
      prim->v0 = D_801EF77F[band];
      prim->u1 = u + 0x3F;
      prim->v1 = D_801EF77F[band];
      prim->u2 = u;
      prim->v2 = D_801EF77F[band] + (D_801EF787[band] - 1);
      prim->u3 = u + 0x3F;
      prim->v3 = D_801EF77F[band] + (D_801EF787[band] - 1);
      RotTransPers4(shape, shape + 1, shape + 2, shape + 3,
                    (long *)&prim->x0, (long *)&prim->x1, (long *)&prim->x2,
                    (long *)&prim->x3, &p, &flag);
      prim->r0 = scratchpadWidthState;
      prim->g0 = scratchpadCentreXState;
      prim->b0 = scratchpadCentreYState;
      linkGridPrimitive(x, y, 1, 0x28);
      i++;
    } while ((u8)i < 0x21);
    row++;
  } while (row < 9);
}
