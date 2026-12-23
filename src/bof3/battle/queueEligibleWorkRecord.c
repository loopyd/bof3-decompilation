#include "bof3/battle/battle03_internal.h"

/* @source 0x801D6818
 * @behavior Scans the battle-local work records from the D_801462E5 cursor up to
 * the volatile localBattlerCount, skipping every record checkBattlerInactiveFlag4000 reports
 * unavailable; for the first record whose battlerFlagRecords flag word carries bit 0 or
 * bit 1 it raises flag 0x2000 on that record's battlerGuardFlagTable flag word, allocates
 * the queued slot-store entry for kind 0xB when the record's workRecordField79Table byte is
 * 4 and for kind 0xC otherwise, clearing bit 0 of the three 0x801EC048 status
 * records first, then publishes the record pointer into the entry +0x74 pointer
 * and advances both the cursor and the battle state byte 0x801462E2; when the
 * scan exhausts it advances only the state byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
/* Matching note: the scan cursor keeps the addressed 0x801462E5 byte in one base
 * register for the whole body, which also reaches the paired state byte
 * 0x801462E2 as a -3 displacement; the advance increment is shared by both skip
 * arms because the original has exactly one increment-and-test block. Each
 * allocation arm scales the slot to eight-byte units before the common store. */
void queueEligibleWorkRecord(void) {
  u8* cursor;
  u8* start;
  u8* work_base;
  u32 flags;
  u32 slot_units;
  u8  index;
  u8  current;

  start = &D_801462E5;
  if (*(volatile u8*)start < localBattlerCount) {
    cursor = start;
    work_base = (u8*)partyWorkRecordTable;
    do {
      if (checkBattlerInactiveFlag4000(*cursor) != 0u) {
        goto advance;
      }
      flags = battlerFlagRecords[*cursor].flags_00;
      if ((flags & 1u) == 0u) {
        if ((flags & 2u) == 0u) {
          goto advance;
        }
      }
      battlerGuardFlagTable[*cursor].flags_00 |= 0x2000u;
      if (partyWorkRecordTable[*cursor].unk_79 == 4u) {
        slot_units = (claimFreeActionSlot(0u, 0xBu) & 0xffu) * (sizeof(Battle03SlotStore) / 8u);
        current = *cursor;
      } else {
        index = 0u;
        do {
          battleLocalStatusArray[index].flags_00 &= 0xFFFFFFFEu;
          index += 1u;
        } while (index < 3u);
        slot_units = (claimFreeActionSlot(0u, 0xCu) & 0xffu) * (sizeof(Battle03SlotStore) / 8u);
        current = D_801462E5;
      }
      ((Battle03SlotStore*)((u8*)queuedSlotStoreTable + slot_units * 8u))->ptr_74 =
          current * 0x140u + (u32)work_base;
      *cursor += 1u;
      cursor[-3] += 1u;
      return;
    advance:
      *cursor += 1u;
    } while (*cursor < localBattlerCount);
  }
  {
    volatile u8* state;

    state = &battleDispatchStep;
    *state += 1u;
  }
}
