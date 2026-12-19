#include "bof3/bof3.h"
#include "gpu/prim.h"

extern void prepareCursorPrimitive(TILE_1* arg0); /* @source 0x8017AA30 @kind function */
extern void func_801AFF04(const void* arg0, void* arg1); /* @source 0x801AFF04 @kind function */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 @kind function */

typedef struct Area14313WorkRecord {
  u8 unk_00;
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  s32 unk_04;
  s32 unk_08;
  s32 unk_0c;
  s32 unk_10;
  s32 unk_14;
} Area14313WorkRecord;

/* @source 0x801F2DB8
 * @behavior Per-record tile emitter called by the work-table update at
 *           0x801F2EF0 for each live record of the 0x18-byte work table at
 *           0x800E4800, receiving that record pointer and returning nothing.
 *           It runs only while record byte +3 is nonzero. It takes the shared
 *           primitive cursor g_PrimCursor, stamps a one-pixel TILE_1 through
 *           prepareCursorPrimitive, projects the three-word point at record +4 through
 *           func_801AFF04 into the packet position pair, clears the packet red,
 *           green and blue bytes and links the 0xC-byte packet through
 *           linkGridPrimitive with the record words at +4 and +8 and kind 0. It
 *           then arms SetDrawMode at the cursor with
 *           GetTPage(0, 2, 0x3C0, 0), links that 0xC-byte draw-mode packet with
 *           the same record pair and kind 0, takes a TILE at the cursor, stamps
 *           it through SetTile and SetSemiTrans(1), projects the same record
 *           point into its position pair, stores 3 into its width and height and
 *           8 into its red, green and blue bytes, subtracts one from both
 *           position halfwords and links the 0x10-byte packet with kind 0. Its
 *           0x58-byte frame keeps $ra, $s2, $s1 and $s0 across the calls
 *           beside an unused 0x30-byte local region that reproduces the
 *           original frame size.
 *           Name evidence: the single caller passes a work-table record and the
 *           body draws that record's projected dot and 3x3 tile. Levers: data
 *           and carve are ineligible because the row opens on its own prologue
 *           and closes on jr $ra at the next declared entry; clone is ineligible
 *           because a payload scan of 398 extracted payloads found only the self
 *           match both unmasked and with its 15 jal words masked.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWorkRecordTile(Area14313WorkRecord* record) {
  TILE_1* dot;
  TILE* tile;
  u8 scratch[0x30];

  if (record->unk_03 != 0) {
    dot = (TILE_1*)g_PrimCursor;
    prepareCursorPrimitive(dot);
    func_801AFF04(&record->unk_04, &dot->x0);
    dot->b0 = 0;
    dot->g0 = 0;
    dot->r0 = 0;
    linkGridPrimitive(record->unk_04, record->unk_08, 0, 0xC);
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 2, 0x3C0, 0), 0);
    linkGridPrimitive(record->unk_04, record->unk_08, 0, 0xC);
    tile = (TILE*)g_PrimCursor;
    SetTile(tile);
    SetSemiTrans(tile, 1);
    func_801AFF04(&record->unk_04, &tile->x0);
    tile->w = 3;
    tile->h = 3;
    tile->b0 = 8;
    tile->g0 = 8;
    tile->r0 = 8;
    tile->x0 = tile->x0 - 1;
    tile->y0 = tile->y0 - 1;
    linkGridPrimitive(record->unk_04, record->unk_08, 0, 0x10);
  }
}
