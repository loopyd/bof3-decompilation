#include "bof3/ui/shop00_internal.h"

/* @source 0x801D7444
 * @behavior shop phase step at entry 1 of the phase handler table slotPricePhaseTable,
 *           which the phase dispatcher dispatchUiPhaseTable3 selects with the UI phase
 *           byte D_80148651: it reads the visible slot count through
 *           func_801BDB7C(0), rebuilds the slot list through buildSlotList(0),
 *           submits the texture row 0x1C at row 0x15 through drawEncodedTextAt with
 *           the value returned by resolveTextHandle(0x63) as its fifth argument,
 *           draws the slot price list through renderShopPriceList with the
 *           work-block index byte shopWorkBlockState[0], 0x98, 0x3F, 0 and 0xFF, and
 *           marks the selected row through emitLineRectangleBorder with the
 *           even value (index * 54 + 0x3E) & 0xFFFE alongside 0x11, 0x80, 0x34,
 *           1 and 6. It then reads the pad direction decodePadDirection returns for
 *           the mask 0x5000 of the pad state GAME_FRONT_PAD_STATE and steps the
 *           work-block index byte with it: bit 0x4000 plays cue 0x100 and
 *           increments the index, wrapping it back to zero once the
 *           incremented byte is no longer below the slot count as a signed
 *           byte, and bit 0x1000 plays cue 0x100 and decrements the index,
 *           wrapping it to the count minus one once the decremented byte goes
 *           negative. When the pad state then shares a bit with the confirm
 *           mask confirmPadMaskState the step dispatches on the +0x19 bit-mask byte of
 *           the field record characterIndexTable[(s8)index * 0x140] selects: a nonzero
 *           mask plays cue 0x107, arms the work-block byte chargeArmedState with 1,
 *           the saved-state byte shopTransitionCodeState with 2 and the frame timer
 *           phaseTimer with 0x3C and advances the UI phase byte by six,
 *           while a zero mask plays cue 0x104, clears the main-RAM byte
 *           selectionSlotIndexState and advances the UI phase byte by one. When the pad
 *           state shares a bit with the cancel mask padCancelMaskState instead it
 *           plays cue 0x106, arms chargeArmedState with 0xF, sets the UI phase byte
 *           to 6 and re-arms phaseTimer with 0x3C.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Every read and store of the work-block index goes through the global array
 * itself: the original materialises the cell per use (lui/addiu in the two
 * counted arms, a folded lui plus lb in the confirm test), so a pointer local
 * that stays live across the calls scored 133/157 instructions and 616 bytes
 * with its first difference on the lui of the pointer.
 */
void renderListAcceptCancel(void) {
  u8 count;
  s32 direction;
  s32 offset;
  s32 record_offset;

  count = func_801BDB7C(0);
  buildSlotList(0);
  drawEncodedTextAt(0x1C, 0x15, 0, 0xFF, resolveTextHandle(0x63));
  renderShopPriceList(shopWorkBlockState[0], 0x98, 0x3F, 0, 0xFF);
  emitLineRectangleBorder(0x11, ((s8)shopWorkBlockState[0] * 54 + 0x3E) & 0xFFFE,
                              0x80, 0x34, 1, 6);
  direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0x5000);

  if (direction & 0x4000) {
    queueFrontendCue(0x100);
    if ((s8)(++shopWorkBlockState[0]) >= (s8)count) {
      shopWorkBlockState[0] = 0;
    }
  }
  if (direction & 0x1000) {
    queueFrontendCue(0x100);
    if ((s8)(--shopWorkBlockState[0]) < 0) {
      shopWorkBlockState[0] = count - 1;
    }
  }

  if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
    offset = (s8)shopWorkBlockState[0] * 0x140;
    record_offset = characterIndexTable[offset] * 164;
    if (fieldSlotMaskTable[record_offset] != 0) {
      queueFrontendCue(0x107);
      chargeArmedState = 1;
      shopTransitionCodeState = 2;
      phaseTimer = 0x3C;
      D_80148651 += 6;
    } else {
      queueFrontendCue(0x104);
      selectionSlotIndexState = 0;
      D_80148651 += 1;
    }
  }
  if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    queueFrontendCue(0x106);
    chargeArmedState = 0xF;
    D_80148651 = 6;
    phaseTimer = 0x3C;
  }
}
