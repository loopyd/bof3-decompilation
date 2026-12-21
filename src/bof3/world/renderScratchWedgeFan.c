#include "bof3/bof3.h"
#include "gpu/prim.h"

extern s32 D_80143E6C;

typedef struct ScratchScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} ScratchScreenPoint;

void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void func_801AFFD8(const void* arg0, void* arg1, void* arg2);
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F36C0
 * @behavior Overlay semi-transparent Gouraud wedge fan: arms the draw mode for
 *           the texture page GetTPage(0, 1, 0x2C0, 0x100) on g_PrimCursor,
 *           queues the 0xC-byte draw-mode primitive at ordering-table index 2,
 *           fills the 0x20-byte projection scratch through 0x801AFE18, projects
 *           the position triple at arg0 through 0x801AFF04 and converts the
 *           size pair {arg1, arg1} through 0x801AFFD8. It adds the low bit of
 *           D_80143E6C to the converted first halfword as the radius, seeds the
 *           previous arc point on the horizontal axis, and emits 32
 *           semi-transparent POLY_G3 wedges between that previous point and the
 *           next point sampled through 0x801783C8 and 0x801782FC at a phase that
 *           advances 0x80 per wedge. The first vertex carries the three colour
 *           flag bits of arg2 raised to 0x40 in red, green and blue channels and
 *           both arc vertices are black; each 0x1C-byte packet is queued at
 *           ordering-table index 2. Takes the position triple pointer, the size
 *           value and the colour flags and returns nothing; its 0x78-byte frame
 *           holds four 8-byte screen entries, the projection scratch and $s0-$s6.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderScratchWedgeFan(u8* position, s16 extent, s32 flags) {
  ScratchScreenPoint screen[4];
  u8 scratch[0x20];
  POLY_G3* prim;
  s32 phase;
  u16 angle;
  u8 index;
  u8 red;
  u8 green;
  u8 blue;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x2C0, 0x100), 0);
  GpuAppendPrim(2u, 0x0cu);
  func_801AFE18(scratch);
  func_801AFF04(position, &screen[0]);
  screen[2].y = extent;
  screen[2].x = extent;
  func_801AFFD8(position, &screen[2], &screen[3]);
  red = (u8)((flags & 4) << 4);
  green = (u8)((flags & 2) << 5);
  screen[3].x = (u16)(screen[3].x + (D_80143E6C & 1));
  screen[1].x = (u16)(screen[0].x + screen[3].x);
  screen[1].y = screen[0].y;
  blue = (u8)((flags & 1) << 6);
  phase = 0;
  index = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[0].x;
    prim->y0 = screen[0].y;
    prim->x1 = screen[1].x;
    prim->y1 = screen[1].y;
    phase += 0x80;
    angle = (u16)phase;
    screen[1].x = (u16)(screen[0].x +
                        (((s16)screen[3].x * mathCosineFixed(angle)) >> 12));
    screen[1].y = (u16)(screen[0].y +
                        (((s16)screen[3].x * mathSineFixed(angle)) >> 12));
    prim->x2 = screen[1].x;
    prim->y2 = screen[1].y;
    prim->r0 = red;
    prim->g0 = green;
    prim->b0 = blue;
    prim->r1 = 0;
    prim->g1 = 0;
    prim->b1 = 0;
    prim->r2 = 0;
    prim->g2 = 0;
    prim->b2 = 0;
    index += 1;
    GpuAppendPrim(2u, 0x1cu);
  } while (index < 0x20u);
}
