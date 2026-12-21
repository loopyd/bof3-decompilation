#include "bof3/bof3.h"
#include "gpu/prim.h"

void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Scratchpad vector deck the four quad corners are built in and handed to
 * RotTransPers4, at the four 8-byte vectors starting at 0x1F800014.
 * @source 0x1F800014 @kind unknown
 */
extern SVECTOR scratchpadVectors[];

/* Pointer cell of the work record this overlay publishes and every record
 * handler reads.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Shared overlay state byte: bit 0x04 gates the whole drawing pass.
 * @source 0x8014832E @kind unknown
 */
extern u8 D_8014832E;

/* Shared distance helper of the main executable: returns the projected signed
 * distance of the coordinate pair. */
s16 sampleMapHeight(s32 coord_x, s32 coord_y); /* @source 0x8015477C */

/* Shared primitive texture-state filler of the main executable. */
void func_80155560(u32 command, void* primitive, s32 mode); /* @source 0x80155560 */

/* @source 0x801F314C
 * @behavior Overlay record draw routine called by the six byte-2 state handlers
 *           of the first handler table. It returns without drawing unless bit
 *           0x04 of the shared overlay state byte at 0x8014832E is set. It
 *           chooses the draw-mode texture page from GetGraphType (0x225 for
 *           types 1 and 2, 0x95 otherwise), arms SetDrawMode on the shared
 *           primitive cursor g_PrimCursor with both dither arguments zero, and
 *           appends a 0xC-byte draw-mode packet through appendRenderPrim. It then
 *           seeds the cursor as a POLY_FT4 through SetPolyFT4 and SetShadeTex
 *           and fills the four scratchpad vectors at 0x1F800014 from the work
 *           record halfword at offset 0x30: all four x values take -0x3F40,
 *           corners 0 and 2 take that halfword minus 0x34C0 as y while corners
 *           1 and 3 take it minus 0x35C0, and each corner depth takes
 *           -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000) << 9) / 2 plus 0x40
 *           for corners 0 and 1 and plus 0x180 for corners 2 and 3. The first
 *           two depth calls pass the folded x 0x18000 while the last two load
 *           the first corner x from the deck. RotTransPers4 projects the deck
 *           into the four primitive vertex pairs, func_80155560 fills the
 *           texture state from the fixed word 0x25500123, and a 0x28-byte
 *           packet is appended through appendRenderPrim. Takes no arguments and
 *           returns nothing; the 0x48-byte frame keeps $ra at 0x40 and $s0
 *           through $s3 below it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderDistanceSizedQuad(void) {
  SVECTOR* v;
  POLY_FT4* prim;
  u8* work;
  s16 cx;
  s16 cy;
  s16 hx;
  s16 hy;
  s32 tpage;
  long depth;
  long flag;

  if ((D_8014832E & 4) == 0) {
    return;
  }
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(6, 0xC);

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  v = scratchpadVectors;
  work = D_1F800044;
  cx = -0x3F40;
  v[0].vx = v[1].vx = v[2].vx = v[3].vx = cx;

  cy = FIELD_REF(u16, work, 0x30) - 0x34C0;
  SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x26u) = cy;

  SPAD_REF(s16, 0x1eu) = SPAD_REF(s16, 0x2eu) =
      FIELD_REF(u16, work, 0x30) - 0x35C0;

  SPAD_REF(s16, 0x18u) =
      -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 + 0x40;
  SPAD_REF(s16, 0x28u) =
      -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 + 0x180;

  hx = v[1].vx;
  hy = FIELD_REF(s16, v, 0x0A);

  SPAD_REF(s16, 0x20u) =
      -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 + 0x40;
  SPAD_REF(s16, 0x30u) =
      -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 + 0x180;

  RotTransPers4(v, v + 1, v + 2, v + 3, (long*)&prim->x0, (long*)&prim->x1,
                (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
  func_80155560(0x25500123, (void*)prim, 1);
  GpuAppendPrim(6, 0x28);
}
