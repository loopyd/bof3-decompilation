#include "bof3/bof3.h"

/* Work record handed to this drawer. Its position word at 0x04 is the point
 * projected into the screen workspace, its +0x24 halfword is the quad size
 * pair, its +0x03 byte is the vertex colour and its +0x04/+0x08 words are the
 * two values forwarded to the prim appender. The +0x24 and +0x03 accesses are
 * reloaded per use through the volatile view because the projections and the
 * primitive stores between them can otherwise let the compiler merge them. */
typedef struct RenderProjectedRecordQuadWork {
  u8     field_00;
  u8     field_01;
  u8     field_02;
  u8     field_03;
  s32    field_04;
  s32    field_08;
  s32    field_0c;
  u8     unk_10[4];
  VECTOR field_14;
  u16    field_24;
} RenderProjectedRecordQuadWork;

/* One 8-byte projected screen point of the address-taken local workspace. The
 * shared projector func_801AFF04 fills the first entry's x/y halfword pair at
 * +0x00/+0x02; the drawer writes the +0x24 size pair into the second entry and
 * hands that entry to func_801AFFD8 to convert it in place. */
typedef struct RenderProjectedRecordQuadScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} RenderProjectedRecordQuadScreenPoint;

/* Shared primitive cursor of the main executable, the FT4 packet this helper
 * seeds and submits. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared projection helpers: 0x801AFF04 projects a record point into a screen
 * pair and 0x801AFFD8 converts the size pair in place. */
void func_801AFF04(const void* arg0, void* arg1);
void func_801AFFD8(const void* arg0, void* arg1, void* arg2);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F2D40
 * @behavior Overlay quad drawer called by this target's work-record
 *           dispatcher 0x801F3034 once for every active record it stepped. It
 *           seeds the shared primitive cursor g_PrimCursor as a translucent
 *           textured quad with SetPolyFT4 and SetSemiTrans(..., 1), projects
 *           the record's word at +0x04 into the first address-taken local
 *           screen point through func_801AFF04, writes the record's +0x24
 *           halfword twice into the second local screen point and converts that
 *           pair in place through func_801AFFD8. It then centres the quad on
 *           the projected point: x0/y0 take the projected pair minus half the
 *           size pair taken as signed halfwords, the far x edge adds the
 *           unsigned size halfword to the near x edge, the far y edge adds the
 *           unsigned size halfword to the near y edge, and the second and third
 *           edges repeat those sums. setUVWH textures the quad with one 32x32
 *           texel cell at (0xE0, 0x30), clut comes from GetClut(0xA0, 0x1E3),
 *           tpage from GetTPage(0, 2, 0x2C0, 0x100), the r0/g0/b0 bytes each
 *           reload the record's +0x03 byte, and linkGridPrimitive submits the
 *           0x28-byte packet with the record's +0x04 and +0x08 words as kind
 *           2. Its 0x40-byte frame holds the four 8-byte screen points at
 *           +0x10..+0x2F and the saved $s0 to $s2 plus $ra.
 * @status partial
 * @match 93.28
 * @residual live gate 111/119 instructions, 476 -> 472 bytes (-4), first
 *           difference at byte +0x0188: original stores the GetTPage result
 *           with sh v0,0x16(s0) before the three colour-byte loads while this
 *           build delays that store to just before the submit call and uses
 *           v1 for the colour loads, leaving one fewer unfilled load-delay
 *           nop. The statement order follows the byte-identical-shape sibling
 *           at 0x801F2DF8 in emi/world00/area024/14 that differs in one
 *           constant word (the GetTPage page argument) and carries the same
 *           residual; the exact sibling at 0x801F312C in emi/world03/area125/13
 *           shares the tail shape but computes its channel values. Measured
 *           shapes: colour local with volatile work view 110/119 at 472 bytes;
 *           colour local with a volatile byte view of the primitive 111/119 at
 *           472 bytes (retained); direct field writes 109/119 at 468; tint
 *           pointer 109/119 at 468; non-volatile cast view 109/119 at 460;
 *           separate r/g/b locals and grouped loads 109/119 at 468; raw byte
 *           pointer 109/119 at 468; clut/tpage locals 109/119 at 476 with first
 *           difference at +0x0184; volatile byte stores without the local
 *           110/119 at 468; all-primitive volatile view 109/119 at 476 with
 *           first difference at +0x0180; volatile tpage store alone 110/119 at
 *           472; volatile clut and tpage 110/119 at 476 with first difference
 *           at +0x0180; tpage stored before clut 73/119; colour triple stored
 *           before the clut/tpage pair 89/119.
 */
void renderProjectedRecordQuad(const void* arg0) {
  RenderProjectedRecordQuadScreenPoint            screen[4];
  const volatile RenderProjectedRecordQuadWork*   work;
  const void*                                     object;
  POLY_FT4*                                       prim;
  u16                                             size;
  u8                                              color;

  work = (const volatile RenderProjectedRecordQuadWork*)arg0;
  object = (const void*)((const u8*)arg0 + 4u);
  prim = (POLY_FT4*)g_PrimCursor;

  SetPolyFT4(prim);
  SetSemiTrans(prim, 1);

  func_801AFF04(object, &screen[0]);
  size = work->field_24;
  screen[1].x = size;
  size = work->field_24;
  screen[1].y = size;
  func_801AFFD8(object, &screen[1], &screen[1]);

  prim->x0 = screen[0].x - ((s16)screen[1].x >> 1);
  prim->y0 = screen[0].y - ((s16)screen[1].y >> 1);
  prim->x1 = (screen[0].x - ((s16)screen[1].x >> 1)) + (s16)screen[1].x;
  prim->y1 = screen[0].y - ((s16)screen[1].y >> 1);
  prim->x2 = screen[0].x - ((s16)screen[1].x >> 1);
  prim->y2 = (screen[0].y - ((s16)screen[1].y >> 1)) + (s16)screen[1].y;
  prim->x3 = (screen[0].x - ((s16)screen[1].x >> 1)) + (s16)screen[1].x;
  prim->y3 = (screen[0].y - ((s16)screen[1].y >> 1)) + (s16)screen[1].y;
  setUVWH(prim, 0xe0, 0x30, 0x1f, 0x1f);
  prim->clut = GetClut(0xa0, 0x1e3);
  prim->tpage = GetTPage(0, 2, 0x2c0, 0x100);
  color = work->field_03;
  ((volatile u8*)prim)[4] = color;
  color = work->field_03;
  ((volatile u8*)prim)[5] = color;
  color = work->field_03;
  ((volatile u8*)prim)[6] = color;

  linkGridPrimitive(work->field_04, work->field_08, 2, 0x28);
}
