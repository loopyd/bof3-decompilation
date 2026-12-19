#include "bof3/battle/battle03_internal.h"

/* @source 0x801E1BA8
 * @behavior Allocates the queued slot-store entry for mode byte 5 through
 * claimFreeActionSlot, then publishes the scratch record position halfwords +0x2e and
 * +0x30 into that entry as the scratch half minus the signed byte pair selected
 * by local work byte +0x79 in the 2-byte-stride table at scratchDeltaXTable, and
 * increments the scratch record byte +0x02.
 * @status exact
 * @match 100.00
 * @residual none
 */
void storeScratchHalvesEntry(void) {
  Battle03LocalWork* work;
  u8*                scratch;
  Battle03SlotStore* record;
  u32                index;

  index = claimFreeActionSlot(0u, 5u) & 0xffu;
  record = &queuedSlotStoreTable[index];
  work = publishedWorkRecordState;
  scratch = (u8*)D_1F800044;
  /* the deltas are loaded unsigned (lbu) and sign-extended for the subtraction */
  record->unk_2e = *(u16*)(scratch + 0x2e) - (s8)scratchDeltaXTable[work->unk_79 * 2];
  record->unk_30 = *(u16*)(scratch + 0x30) - (s8)scratchDeltaYTable[work->unk_79 * 2];
  scratch[2]++;
}
