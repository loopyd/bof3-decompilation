#include "bof3/battle/battle03_internal.h"

/* @source 0x801E1EC0
 * @behavior Allocates the queued slot-store entry for mode byte 0xF through
 * claimFreeActionSlot, copies the 0x74-byte head of the partyWorkRecordTable work record
 * selected by battle byte 0x80146374 into that entry, re-initializes the entry
 * bytes +0x01..+0x06 (with 0xF at +0x05), stores the allocated index at +0x0B
 * and publishes the scratch work pointer at +0x74, then raises bit 0x40 of the
 * scratch work flags, sets the scratch bytes +0x09/+0x0A to 0x10 and increments
 * the scratch byte +0x02.
 * @status exact
 * @match 100.00
 * @residual none
 */
void copySelectedWorkQueued(void) {
  Battle03LocalWork* scratch;
  Battle03SlotStore* record;
  Battle03SlotBody*  src;
  u8                 index;

  index = (u8)claimFreeActionSlot(0u, 0xFu);
  record = &queuedSlotStoreTable[index];
  src = (Battle03SlotBody*)&partyWorkRecordTable[actingBattlerIndex];
  *(Battle03SlotBody*)record = *src;
  queuedSlotStoreTable[index].unk_06 = 0u;
  queuedSlotStoreTable[index].unk_05 = 0xFu;
  queuedSlotStoreTable[index].unk_01 = 0u;
  queuedSlotStoreTable[index].unk_02 = 0u;
  queuedSlotStoreTable[index].unk_03 = 0u;
  queuedSlotStoreTable[index].unk_04 = 0u;
  queuedSlotStoreTable[index].unk_0b = index;
  scratch = D_1F800044;
  queuedSlotStoreTable[index].ptr_74 = (u32)scratch;
  scratch->flags_00 |= 0x40u;
  D_1F800044->unk_09 = 0x10u;
  D_1F800044->pad_0a[0] = 0x10u;
  D_1F800044->unk_02 += 1u;
}
