#include "bof3/ui/shop00_internal.h"

/* @source 0x801DF6A8
 * @behavior shop screen draw called with no arguments by the phase step
 *           finishListCursorsStep, the cursor/confirm handler
 *           renderPickSwapSaved and
 *           the sub-step handler gateDimTileSubstep: it first emits the shop screen
 *           background through
 *           renderBackgroundTilesKind with the main-RAM index
 *           byte spriteGridIndexState,
 *           reads the visible-list length through func_801BDB7C(0) and draws
 *           the shop panel strip through renderPanelStrip with the fixed panel
 *           arguments 0x14, 0x12, 0x118 and 0x13 plus the main-RAM CLUT-bank
 *           byte clutBank. While the slot index stays below that length it
 *           draws each visible slot through the field-list emitter
 *           renderPartyMemberBox with the fixed x 0x11, the even row offset
 *           (slot * 54 + 0x3E) & 0xFFFE, the field-record index
 *           fieldRecordIndexTable[D_80144F5A[slot]] and bit 1 of that record's flag byte
 *           fieldRecordFlagTable shifted down to 0/1, then formats the one-based slot
 *           ordinal through sprintf into the shared text buffer D_80145AD4
 *           with the EMI-local "%d" format string slotOrdinalFormatStrings and draws it
 *           through the main-exe text emitter drawGlyphString at x 0x1A by the
 *           sign-extended row y slot * 54 + 0x43 with the alignment constant
 *           that same flag bit selects (7 when set, 0 when clear). Afterwards
 *           it emits the slidable off-screen slot region through func_801DF00C
 *           at the fixed position (0x96, 0x3B) and marks both shop selections
 *           through emitLineRectangleBorder with the D_801E5BC8[slot]
 *           [column] coordinate pair, the sprite/palette constants 0x7E/0x30
 *           when the cell's flag byte is set and 0x80/0x34 when it is clear:
 *           first the saved pair D_8014865A/selectionSlotIndexState unless the saved kind
 *           byte still holds the 0x7F "no saved selection" sentinel, with the
 *           selection argument 0, then the live cursor pair
 *           D_80148658/D_80148659 with the selection argument 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
/* Unlike the sliding sibling renderNumberedShopStrip every
 * offset here is a constant: the original materializes 0x11, 0x1A and 0x96
 * directly, so no frame-timer pointer group exists. The field-record flag byte
 * is read twice per slot - once as the caller's bit-1 test and once for the
 * text alignment - because sprintf sits between the two uses and the original
 * reloads it rather than keeping it live. The saved slot index selectionSlotIndexState is
 * declared u8 for the site that reads it zero-extended; this function indexes
 * the geometry table with the signed byte the original loads here, so the
 * signed view is local to this use. */
void renderShopListCursors(void) {
  u8 count;
  u8 slot;

  slot = 0;
  renderBackgroundTilesKind(spriteGridIndexState);
  count = func_801BDB7C(0);
  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  if (count != 0) {
    do {
      u8 record;
      s32 offset;

      record = fieldRecordIndexTable[D_80144F5A[slot]];
      offset = record * 164;
      renderPartyMemberBox(0x11, (u32)(slot * 54 + 0x3E) & 0xFFFE, record,
                    (fieldRecordFlagTable[offset] >> 1) & 1, 0);
      sprintf((char*)D_80145AD4, slotOrdinalFormatStrings, slot + 1);
      drawGlyphString(0x1A, (s16)(slot * 54 + 0x43),
                    (fieldRecordFlagTable[offset] & 2) ? 7 : 0, D_80145AD4);
      slot++;
    } while (slot < count);
  }
  func_801DF00C(0x96, 0x3B);
  if (D_8014865A != 0x7F) {
    ShopSelectionCell* cell;

    cell = &D_801E5BC8[*(s8*)&selectionSlotIndexState][D_8014865A];
    if (cell->unk_04 != 0) {
      emitLineRectangleBorder(cell->x, cell->y, 0x7E, 0x30, 0, 6);
    } else {
      emitLineRectangleBorder(cell->x, cell->y, 0x80, 0x34, 0, 6);
    }
  }
  {
    ShopSelectionCell* cell;

    cell = &D_801E5BC8[D_80148659][D_80148658];
    if (cell->unk_04 != 0) {
      emitLineRectangleBorder(cell->x, cell->y, 0x7E, 0x30, 1, 6);
    } else {
      emitLineRectangleBorder(cell->x, cell->y, 0x80, 0x34, 1, 6);
    }
  }
}
