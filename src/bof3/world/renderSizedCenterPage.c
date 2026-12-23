#include "bof3/bof3.h"

/* Scratchpad deck of the four 8-byte vectors the quad corners are built in and
 * handed to RotTransPers4, based at 0x1F800014.
 * @source 0x1F800014 @kind unknown
 */
extern SVECTOR scratchpadVectors[];

/* Shared primitive cursor of the main executable, the FT4 packet this helper
 * seeds and submits.
 * @source 0x8014598C @kind bss
 */
extern u8* g_PrimCursor;

/* Fixed-address main-executable helpers: the primitive texture-state filler and
 * the output-slot appender. */
void func_80155560(u32 command, void* primitive, s32 mode); /* @source 0x80155560 */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 */

/* @source 0x801F4160
 * @behavior Overlay quad helper. It seeds the shared primitive cursor
 *           g_PrimCursor as a textured quad with SetPolyFT4 and clears its
 *           shade texture, then fills the four scratchpad vectors at
 *           0x1F800014 with a square centred on the fixed point
 *           (-0x3500, -0x1F00, -0x80) whose half-extent is the first argument
 *           shifted left by two: the low-x corners 0/2 take
 *           -0x3500 - extent and the high-x corners 1/3 take extent - 0x3500,
 *           the low-y corners 0/1 take -0x1F00 - extent and the high-y corners
 *           2/3 take extent - 0x1F00, and every z is -0x80. RotTransPers4
 *           projects those four vectors into the primitive's four vertex
 *           pairs, func_80155560 fills the packet's texture state from
 *           0x25100100 plus the second argument's 5-bit page field shifted left
 *           by sixteen, and the 0x28-byte packet is linked into output slot 5
 *           through appendRenderPrim. Its only caller is this target's progress
 *           handler 0x801F405C, which passes the same work byte twice as the
 *           extent and the page field. Takes the extent and the page field,
 *           returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderSizedCenterPage(s32 size, s32 page) {
  SVECTOR*  v;
  SVECTOR*  corner1;
  SVECTOR*  corner2;
  POLY_FT4* prim;
  s32       extent;
  s16       lo;
  s16       hi;
  s16       ylo;
  s16       yhi;
  long      depth;
  long      flag;

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  extent = size << 2;
  lo = -0x3500 - extent;
  hi = extent - 0x3500;
  ylo = -0x1F00 - extent;
  yhi = extent - 0x1F00;

  v = scratchpadVectors;
  corner1 = v + 1;
  corner2 = v + 2;
  v[0].vx = v[2].vx = lo;
  v[1].vx = v[3].vx = hi;
  SPAD_REF(SVECTOR, 0x2cu).vz = -0x80;
  SPAD_REF(SVECTOR, 0x24u).vz = -0x80;
  SPAD_REF(SVECTOR, 0x1cu).vz = -0x80;
  SPAD_REF(SVECTOR, 0x14u).vz = -0x80;
  SPAD_REF(s16, 0x1eu) = ylo;
  SPAD_REF(s16, 0x16u) = ylo;
  SPAD_REF(s16, 0x2eu) = yhi;
  SPAD_REF(s16, 0x26u) = yhi;

  RotTransPers4(v, corner1, corner2, v + 3, (long*)&prim->x0,
                (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3,
                &depth, &flag);

  func_80155560(((page & 0xF8) << 16) + 0x25100100, (void*)prim, 1);
  appendRenderPrim(5, 0x28);
}
