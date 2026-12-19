#include "bof3/ui/shop00_internal.h"

/* @source 0x801D7960
 * @behavior shop phase step at entry 3 of the phase handler table slotPricePhaseTable,
 *           which the phase dispatcher dispatchUiPhaseTable3 selects with the UI phase
 *           byte D_80148651: builds the shop slot list through buildSlotList(0),
 *           submits the texture row 0x1C at row 0x15 through drawEncodedTextAt with
 *           the value returned by resolveTextHandle(0x6D) as its fifth argument,
 *           sets up the field record through renderShopPriceList with the
 *           work-block index byte shopWorkBlockState[0], 0x98, 0x3F, 0 and the
 *           main-RAM byte selectionSlotIndexState, then draws the panel through
 *           emitLineRectangleBorder with the even value
 *           (index * 54 + 0x3E) & 0xFFFE alongside 0x11, 0x80, 0x34, 0 and 6.
 *           When the two-option prompt helper renderOptionPromptChoice reports a choice
 *           through a nonzero low byte, the step charges the selection: it
 *           re-arms the work-block byte chargeArmedState with 0xC, the frame timer
 *           phaseTimer with 0x3C and advances the UI phase byte D_80148651 by
 *           two, then subtracts 10 per level of the field record selected by
 *           characterIndexTable[(s8)shopWorkBlockState[0] * 0x140] from the main-RAM value
 *           partyMoney; that level is the +6 byte of the record, reached through
 *           the owning table characterRecordTable so the offset folds into the same %lo
 *           immediate the original encodes (the same byte the header declares at
 *           0x8014496E for the first record). When the prompt helper reports a
 *           choice while that selection byte is zero instead, the step plays the
 *           cancel cue 0x106 through queueFrontendCue and rolls the UI phase byte
 *           back by two.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The selection byte is tested through a signed pointer view because the
 * original loads it with `lb` (as the sibling renderOptionPromptChoice does at its own
 * signed test) while the same cell is read zero-extended elsewhere.
 *
 * The main-RAM value partyMoney is written through a pointer local: the original
 * materializes its address once, before the level load, and both the read and
 * the write of the read-modify-write use that one base at offset 0. The level is
 * read into a local at the original's load position, which precedes the three
 * arming stores.
 */
void drawListChargeConfirm(void) {
  u8* work;
  s32* value;
  s32 record_offset;
  s32 level;

  buildSlotList(0);
  drawEncodedTextAt(0x1C, 0x15, 0, 0xFF, resolveTextHandle(0x6D));
  work = shopWorkBlockState;
  renderShopPriceList(work[0], 0x98, 0x3F, 0, selectionSlotIndexState);
  emitLineRectangleBorder(0x11, ((s8)work[0] * 54 + 0x3E) & 0xFFFE, 0x80,
                              0x34, 0, 6);
  if ((u8)renderOptionPromptChoice()) {
    if (*(s8*)&chargeArmedState) {
      value = &partyMoney;
      record_offset = characterIndexTable[(s8)work[0] * 0x140] * 164;
      level = characterRecordTable[record_offset + 6];
      chargeArmedState = 0xC;
      phaseTimer = 0x3C;
      D_80148651 += 2;
      *value -= level * 10;
    } else {
      queueFrontendCue(0x106);
      D_80148651 -= 2;
    }
  }
}
