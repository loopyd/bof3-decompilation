#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * as g_battle_work. The original loads the cell once before the frame setup for
 * the scale publish, once inside each pass for the origin words 0x34 and 0x38,
 * and once more after RotTransPers4 for the work-byte-2 tint branch, with the
 * two later colour expressions re-forming the cell themselves. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad scale word at 0x1F800000, published once as work byte 9 shifted
 * left two and reloaded with lw after every sampler call, the word width the
 * signed products below show. The original keeps this address in a saved
 * register for the whole body. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad vertex base at 0x1F80001C, the x halfword of the second vertex of
 * the quad at 0x1F800014. The original forms this address with its own lui and
 * addiu pair and derives the four-vertex base by subtracting eight bytes, so
 * the band seed writes through this pointer while the longitude walk writes
 * through the derived base. */
extern u16 D_1F80001C; /* @source 0x1F80001C @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine samples
 * of a 12-bit turn in the fixed-point scale the shift-right-twelve products
 * divide out. Every vertex component is its own call. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared primitive linker at 0x80155A08: it resolves the screen cell through
 * the shared cell-size pair, links the primitive at g_PrimCursor with the
 * given output list and advances the cursor by the given size. This body links
 * the 0xC-byte draw-mode packet and the 0x18-byte flat quad of every pass into
 * output list 2 from the pass origin. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared libgpu POLY_F4 initialiser at 0x8017A9A4, sitting between the cursor
 * read and SetSemiTrans as the draw-group siblings place their seed helper. */
extern void func_8017A9A4(void *arg0); /* @source 0x8017A9A4 */

/* Shared graphic-type query feeding the draw-mode texture-page argument. */
s32 GetGraphType(void);

/* @source 0x801F02FC
 * @behavior Semi-transparent flat-quad band mesh of this overlay draw group,
 *           reached only by the jal in dispatchBetweenModeCalls between
 *           renderWorkObjectMatrix and PopMatrix; it takes no arguments and
 *           returns nothing. It reads the work-object pointer cell at
 *           0x1F800044 once for unsigned byte 9, publishes byte 9 shifted left
 *           two as the 0x1F800000 scale word, and walks eight latitude bands
 *           from outer phase 0x400 and band phase 0x500, incrementing both by
 *           0x100 while the band phase is below 0xD00. Every band seeds the
 *           second and fourth vertices of the quad frame through the
 *           0x1F80001C base at longitude zero from the 0x801782FC sine and
 *           0x801783C8 cosine samples scaled by the two band radii, the first
 *           group at 0x1F80001C and the second at 0x1F80002C.
 *           Sixteen longitude steps follow: each copies the second vertex into
 *           the first and the fourth into the third at unsigned halfword width,
 *           rebuilds the second and fourth vertices at the running phase
 *           i << 8 with the double shift-right-twelve scale, and takes the
 *           fourth vertex x and y shifted left nine plus the work object words
 *           0x34 and 0x38 as the packet origin. It selects draw page 0x2A5 for
 *           GetGraphType answers 1 and 2 and 0xB5 otherwise, arms SetDrawMode
 *           on g_PrimCursor with dfe 0, dtd 1 and a null RECT, links the
 *           0xC-byte draw-mode packet into output list 2, seeds the cursor
 *           POLY_F4 through func_8017A9A4, marks it semi-transparent, and
 *           projects the four vertices through RotTransPers4 into the packet
 *           vertex pairs at 0x08 through 0x14. The flat colour comes from the
 *           re-read unsigned work byte 2: below 5 the packet takes 0x80 red,
 *           0x10 green and 0x10 blue; otherwise red is -0x7F minus sixteen
 *           times work byte 0xA and both green and blue are 0x11 minus twice
 *           that countdown, each of the two colour expressions re-reading the
 *           pointer cell, and a 0x18-byte packet link closes the pass. The
 *           0x58-byte frame keeps $ra, all nine callee-saved registers and the
 *           six outgoing stack words. No payload under out/binaries repeats
 *           this 0x4CC-byte span, with or without its call and jump immediates
 *           masked, so the clone lever is ineligible; the clean-C shape follows
 *           the same-family flat-quad band sources renderHemisphereCentredLeading
 *           and renderShadedQuadRing. The green-channel store sits in a
 *           single-iteration scope that keeps the first CSE pass from merging
 *           its 0x11 constant with the blue-channel one before loop motion, the
 *           same scope form the exact sibling renderGradedDiscFan uses.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFadedQuadBands(
    void) {
  POLY_F4 *prim;
  SVECTOR *shape;
  SVECTOR *next;
  s32 *cells;
  s32 *base;
  long depth;
  long flag;
  s32 tpage;
  s32 phase;
  s32 band;
  s32 outer;
  s32 i;
  s32 x;
  s32 y;

  base = &scratchpadTypeFlagsTable;
  *base = g_battle_work[9] << 2;
  cells = base;
  next = (SVECTOR *)&D_1F80001C;
  shape = next - 1;
  band = 0x500;
  outer = 0x400;
  do {
    next[0].vx =
        (mathSineFixed(0) * ((mathCosineFixed(outer) * *cells) >> 12)) >> 12;
    next[0].vy =
        (mathCosineFixed(0) * ((mathCosineFixed(outer) * *cells) >> 12)) >> 12;
    next[0].vz = (mathSineFixed(outer) * *cells) >> 12;
    next[2].vx =
        (mathSineFixed(0) * ((mathCosineFixed(band) * *cells) >> 12)) >> 12;
    next[2].vy =
        (mathCosineFixed(0) * ((mathCosineFixed(band) * *cells) >> 12)) >> 12;
    next[2].vz = (mathSineFixed(band) * *cells) >> 12;
    i = 1;
    do {
      phase = i << 8;
      shape[0].vx = *(u16 *)&shape[1].vx;
      shape[0].vy = *(u16 *)&shape[1].vy;
      shape[0].vz = *(u16 *)&shape[1].vz;
      shape[1].vx =
          (mathSineFixed(phase) * ((mathCosineFixed(outer) * *cells) >> 12)) >>
          12;
      shape[1].vy =
          (mathCosineFixed(phase) * ((mathCosineFixed(outer) * *cells) >> 12)) >>
          12;
      shape[1].vz = (mathSineFixed(outer) * *cells) >> 12;
      shape[2].vx = *(u16 *)&shape[3].vx;
      shape[2].vy = *(u16 *)&shape[3].vy;
      shape[2].vz = *(u16 *)&shape[3].vz;
      shape[3].vx =
          (mathSineFixed(phase) * ((mathCosineFixed(band) * *cells) >> 12)) >> 12;
      shape[3].vy =
          (mathCosineFixed(phase) * ((mathCosineFixed(band) * *cells) >> 12)) >> 12;
      shape[3].vz = (mathSineFixed(band) * *cells) >> 12;
      x = (shape[3].vx << 9) + FIELD_REF(s32, g_battle_work, 0x34u);
      y = (shape[3].vy << 9) + FIELD_REF(s32, g_battle_work, 0x38u);
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x2A5;
      } else {
        tpage = 0xB5;
      }
      SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
      linkGridPrimitive(x, y, 2, 0xC);
      prim = (POLY_F4 *)g_PrimCursor;
      func_8017A9A4(prim);
      SetSemiTrans(prim, 1);
      RotTransPers4(shape, shape + 1, shape + 2, shape + 3, (long *)&prim->x0,
                    (long *)&prim->x1, (long *)&prim->x2, (long *)&prim->x3,
                    &depth, &flag);
      if (g_battle_work[2] < 5u) {
        prim->r0 = 0x80;
        prim->g0 = 0x10;
        prim->b0 = 0x10;
      } else {
        prim->r0 = -0x7F - (g_battle_work[0xA] << 4);
        do {
          prim->g0 = 0x11 - (g_battle_work[0xA] << 1);
        } while (0);
        prim->b0 = 0x11 - (g_battle_work[0xA] << 1);
      }
      linkGridPrimitive(x, y, 2, 0x18);
      i++;
    } while (i < 0x11);
    band += 0x100;
    outer += 0x100;
  } while (band < 0xD00);
}
