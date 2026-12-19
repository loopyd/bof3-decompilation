#include "bof3/bof3.h"
#include "gpu/prim.h"

typedef struct TrailScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} TrailScreenPoint;

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared projection scratch filler of the main executable. */
void func_801AFE18(void* arg0);

/* Shared projector of the main executable: projects the three-word point at
 * arg0 into the halfword pair at arg1. */
void func_801AFF04(const void* arg0, void* arg1);

/* Shared rotation pair of the main executable: 12-bit angle samples in the
 * fixed-point scale the << 5 offsets below use. */
s32 mathCosineFixed(s32 arg0);
s32 mathSineFixed(s32 arg0);

void appendRenderPrim(u8 arg0, u8 arg1);

/* @source 0x801F38DC
 * @behavior Draws a textured quad trail around the position stored in the work
 *           record published at the scratchpad pointer cell 0x1F800044. It fills
 *           the 0x20-byte projection scratch through func_801AFE18, copies the
 *           record words 0x0C through 0x18 as the base vector and reads the
 *           record halfword 0x20 as the turn angle. The base is offset by
 *           mathCosineFixed for x and mathSineFixed for y shifted left five, with
 *           the z word lowered by the record word 0x24 and clamped no lower
 *           than the record word 0x14; func_801AFF04 projects that point into
 *           the first screen pair. A second copy of the point takes the z word
 *           clamped no higher than the record word 0x1C and is projected into
 *           the second screen pair. While the working depth stays below the
 *           record word 0x1C plus 0x1000000 the body emits a POLY_FT4 at
 *           g_PrimCursor with SetPolyFT4 and semi-transparency off: it copies
 *           the previous two screen pairs as the first corners, advances the
 *           angle by 0x100 and the depth by 0x100000, projects the updated pair
 *           into the next two corners, writes texture coordinates
 *           (0x7F,0xBF), (0x7F,0xA0), (0x60,0xBF) and (0x60,0xA0) with colour
 *           0x80, takes the texture page from GetTPage(1, 0, 0x140, 0x100) and
 *           the colour lookup from GetClut(0, 0x1E7), and queues the 0x28-byte
 *           packet under ordering-table slot 1. Takes no arguments, returns
 *           nothing and uses a 0x80-byte frame that keeps $ra and $s0-$s5 along
 *           with the base copy, the point, the two screen pairs and the
 *           projection scratch. The roles of the record fields beyond their
 *           offsets stay described by address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTexturedTrailQuads(
    void) {
  VECTOR base;
  VECTOR point;
  TrailScreenPoint screen[2];
  u8 scratch[0x20];
  POLY_FT4* prim;
  u16 angle;
  u8 colour_a;
  u8 colour_b;

  func_801AFE18(scratch);
  angle = *(u16*)(scratchpadWorkPointer + 0x20);
  base = *(VECTOR*)(scratchpadWorkPointer + 0x0C);
  point.vx = base.vx + (mathCosineFixed(angle) << 5);
  point.vy = base.vy + (mathSineFixed(angle) << 5);
  point.vz = base.vz - *(s32*)(scratchpadWorkPointer + 0x24);
  if (point.vz < *(s32*)(scratchpadWorkPointer + 0x14)) {
    point.vz = *(s32*)(scratchpadWorkPointer + 0x14);
  }
  func_801AFF04(&point, &screen[0]);
  point.vz = base.vz;
  if (*(s32*)(scratchpadWorkPointer + 0x1C) < point.vz) {
    point.vz = *(s32*)(scratchpadWorkPointer + 0x1C);
  }
  func_801AFF04(&point, &screen[1]);
  while (base.vz < *(s32*)(scratchpadWorkPointer + 0x1C) + 0x1000000) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetSemiTrans(prim, 0);
    prim->x0 = screen[0].x;
    prim->y0 = screen[0].y;
    prim->x1 = screen[1].x;
    prim->y1 = screen[1].y;
    angle = (u16)(angle + 0x100);
    base.vz += 0x100000;
    point.vx = base.vx + (mathCosineFixed(angle) << 5);
    point.vy = base.vy + (mathSineFixed(angle) << 5);
    point.vz = base.vz - *(s32*)(scratchpadWorkPointer + 0x24);
    if (point.vz < *(s32*)(scratchpadWorkPointer + 0x14)) {
      point.vz = *(s32*)(scratchpadWorkPointer + 0x14);
    }
    func_801AFF04(&point, &screen[0]);
    point.vz = base.vz;
    if (*(s32*)(scratchpadWorkPointer + 0x1C) < point.vz) {
      point.vz = *(s32*)(scratchpadWorkPointer + 0x1C);
    }
    func_801AFF04(&point, &screen[1]);
    prim->x2 = screen[0].x;
    prim->y2 = screen[0].y;
    prim->x3 = screen[1].x;
    prim->y3 = screen[1].y;
    colour_a = 0xBF;
    colour_b = 0xA0;
    prim->u0 = 0x7F;
    prim->u1 = 0x7F;
    prim->u2 = 0x60;
    prim->u3 = 0x60;
    prim->v0 = colour_a;
    prim->v1 = colour_b;
    prim->v2 = colour_a;
    prim->v3 = colour_b;
    prim->r0 = 0x80;
    prim->g0 = 0x80;
    prim->b0 = 0x80;
    prim->tpage = GetTPage(1, 0, 0x140, 0x100);
    prim->clut = GetClut(0, 0x1E7);
    appendRenderPrim(1, 0x28);
  }
}
