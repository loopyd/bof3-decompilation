#include "bof3/bof3.h"

/* Scratchpad vector deck the four quad corners are built in and handed to
 * RotTransPers4, at the four 8-byte vectors starting at 0x1F800014.
 * @source 0x1F800014 @kind unknown
 */
extern SVECTOR scratchpadVectors[];
/* Pointer cell of the work record this overlay publishes and every record
 * handler of the target reads.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;
/* Shared primitive cursor of the main executable, the primitive this routine
 * seeds as a textured quad.
 * @source 0x8014598C @kind unknown
 */
extern u8* g_PrimCursor;

s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_80155560(u32 arg0, void* arg1, s32 arg2);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F3884
 * @behavior Overlay record draw helper called with an animation frame index
 *           and a size by this target's second-table handler at 0x801F36CC. It
 *           reads the work record published at the scratchpad pointer cell
 *           0x1F800044 and turns its column halfword at 0x36 into the common x
 *           of the four quad corners, ((column - 0x80) << 7) + 0x40, and its
 *           row halfword at 0x3A into the two y values ((row - 0x80) << 7) +
 *           size - 8 and ((row - 0x80) << 7) - size + 8, the first and third
 *           corners taking the first and the second and fourth the second.
 *           Each corner depth is -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000)
 *           << 9) / 2: the first pair of corners subtracts size - 0x40 and adds
 *           8, the second pair adds size + 0x40, and the last two distance
 *           calls reuse the first corner x with the second corner y read back
 *           from the deck. The corners go into the scratchpad vector deck at
 *           0x1F800014; the shared primitive cursor g_PrimCursor is seeded as a
 *           POLY_FT4 with SetPolyFT4 and its shade texture cleared,
 *           RotTransPers4 projects the four corners into the primitive vertex
 *           pairs, func_80155560 fills the texture state from the frame index
 *           added to 0x275000F3, and the grid-cell primitive linker
 *           linkGridPrimitive links the 0x28-byte packet at the record position
 *           pair 0x34/0x38 with kind 1. Takes the frame index and the size,
 *           returns nothing; the 0x50-byte frame keeps $ra at 0x48 and $s0
 *           through $s5 below it, and the record cell is reloaded after the
 *           distance calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCellTexturedQuad(s32 arg0, s32 arg1) {
  SVECTOR* v;
  POLY_FT4* prim;
  s16 cx;
  s16 cy;
  s16 hx;
  s16 hy;
  s32 col;
  s32 row;
  s32 row2;
  s32 inner;
  s32 d;
  long depth;
  long flag;

  v = scratchpadVectors;

  col = FIELD_REF(s16, D_1F800044, 0x36);
  cx = ((col - 0x80) << 7) + 0x40;
  v[0].vx = v[1].vx = v[2].vx = v[3].vx = cx;

  row = FIELD_REF(s16, D_1F800044, 0x3A);
  cy = ((row - 0x80) << 7) + arg1 - 8;
  SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x26u) = cy;

  row2 = FIELD_REF(s16, D_1F800044, 0x3A);
  SPAD_REF(s16, 0x1eu) = SPAD_REF(s16, 0x2eu) =
      ((row2 - 0x80) << 7) - arg1 + 8;

  SPAD_REF(s16, 0x18u) =
      -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 -
      (inner = arg1 - 0x40) + 8;
  d = -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2;
  arg1 = arg1 + 0x40;
  SPAD_REF(s16, 0x28u) = d + arg1;

  hx = v[1].vx;
  hy = FIELD_REF(s16, v, 0x0A);

  SPAD_REF(s16, 0x20u) =
      -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 -
      inner + 8;
  d = -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2;
  d = d + arg1;
  SPAD_REF(s16, 0x30u) = d;

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);
  RotTransPers4(v, v + 1, v + 2, v + 3, (long*)&prim->x0, (long*)&prim->x1,
                (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
  func_80155560(arg0 + 0x275000F3, (void*)prim, 1);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                FIELD_REF(s32, D_1F800044, 0x38), 1, 0x28);
}
