#include "bof3/ui/shop00_internal.h"

/* @source 0x801D7B74
 * @behavior shop panel phase step sharing the entry sequence of the sibling
 *           steps func_801D7CC8 and func_801D7D48: calls
 *           renderShopPriceList with the work-block index byte
 *           shopWorkBlockState[0], 0x98, 0x3F, 0 and the
 *           main-RAM byte selectionSlotIndexState as the fifth argument, then buildSlotList
 *           with 0, then forwards the same work-block index byte read signed to
 *           the shop panel helper emitLineRectangleBorder as the even value
 *           (index * 54 + 0x3E) & 0xFFFE alongside 0x11, 0x80, 0x34, 0 and 6;
 *           when the byte counter tickPhaseTimerAdvance(
 *           &shopWorkBlockState[5], 0xF) returns a
 *           nonzero low byte it publishes 1 << (s8)selectionSlotIndexState into the byte at
 *           fieldSlotMaskTable + 164 * characterIndexTable[(s8)shopWorkBlockState[0] * 0x140], rebuilds
 *           that same 164-byte field record through rebuildFieldRecord and rolls the
 *           UI phase byte D_80148651 back by four.
 * @status exact
 * @match 100.00
 * @residual none
 */
void commitSlotRowFlag(void) {
  u8* work;
  s32 offset;
  s32 record_offset;

  work = shopWorkBlockState;
  renderShopPriceList(work[0], 0x98, 0x3F, 0, selectionSlotIndexState);
  buildSlotList(0);
  emitLineRectangleBorder(0x11, ((s8)work[0] * 54 + 0x3E) & 0xFFFE, 0x80,
                              0x34, 0, 6);
  if ((u8)tickPhaseTimerAdvance(work + 5, 0xF)) {
    offset = (s8)work[0] * 0x140;
    record_offset = characterIndexTable[offset] * 164;
    fieldSlotMaskTable[record_offset] = 1 << (s8)selectionSlotIndexState;
    offset = (s8)work[0] * 0x140;
    record_offset = characterIndexTable[offset] * 164;
    rebuildFieldRecord(characterRecordTable + record_offset);
    D_80148651 -= 4;
  }
}
