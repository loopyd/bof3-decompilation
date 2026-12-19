#include "bof3/bof3.h"

extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 @kind function */
extern void func_801AFF04(const void* arg0, void* arg1); /* @source 0x801AFF04 @kind function */
extern void prepareCursorPrimitive(void* arg0); /* @source 0x8017AA30 @kind function */

typedef struct RecordTileScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} RecordTileScreenPoint;

/* @source 0x801D1758
 * @behavior Per-record tile emitter of the 0x100-entry 0x18-byte-stride work
 * table at 0x800E4800. It first arms the draw mode for texture page 0x3C0/0
 * at the primitive cursor g_PrimCursor, links a 0x0C-byte packet through
 * 0x80155A08 with the record words at +0x04 and +0x08, and projects the
 * three-word vector at +0x04 through 0x801AFF04 into a local screen pair.
 * It then stamps the fixed one-pixel primitive through 0x8017AA30, tags it
 * semi-transparent and places it at that screen pair with red 0x80, green
 * 0x80 or zero and blue 0x80 or zero according to whether the record byte at
 * +0x03 reads non-zero, links the same 0x0C-byte packet, stamps the free-size
 * tile through SetTile and SetSemiTrans, places its corner one pixel up and
 * left of the projected pair with width and height 3 and red 0x20, green 0x20
 * or zero and blue 0x20 or zero by the same record byte test, and links the
 * 0x10-byte packet. It takes the record pointer and returns nothing; its
 * 0x60-byte frame holds the projection workspace at $sp+0x18, the outgoing
 * draw-mode argument at $sp+0x10 and saves $s1, $s0 and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderProjectedRecordTile(u8* record) {
  RecordTileScreenPoint screen[7];
  TILE_1* dot;
  TILE* tile;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x3C0, 0), 0);
  linkGridPrimitive(*(s32*)(record + 4), *(s32*)(record + 8), 0, 0xC);
  func_801AFF04(record + 4, &screen[0]);

  dot = (TILE_1*)g_PrimCursor;
  prepareCursorPrimitive(dot);
  SetSemiTrans(dot, 1);
  dot->x0 = screen[0].x;
  dot->y0 = screen[0].y;
  if (record[3] != 0) {
    dot->r0 = 0x80;
    dot->g0 = 0x80;
    dot->b0 = 0x80;
  } else {
    dot->r0 = 0x80;
    dot->g0 = 0;
    dot->b0 = 0;
  }
  linkGridPrimitive(*(s32*)(record + 4), *(s32*)(record + 8), 0, 0xC);

  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  SetSemiTrans(tile, 1);
  tile->x0 = screen[0].x - 1;
  tile->y0 = screen[0].y - 1;
  tile->w = 3;
  tile->h = 3;
  if (record[3] != 0) {
    tile->r0 = 0x20;
    tile->g0 = 0x20;
    tile->b0 = 0x20;
  } else {
    tile->r0 = 0x20;
    tile->g0 = 0;
    tile->b0 = 0;
  }
  linkGridPrimitive(*(s32*)(record + 4), *(s32*)(record + 8), 0, 0x10);
}
