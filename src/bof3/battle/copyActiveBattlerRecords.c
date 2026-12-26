#include "bof3/battle/battle03_internal.h"

/* @source 0x801DE1D4
 * @behavior Copies each active local and enemy battler work record into a kind
 * 7 queued slot entry: local slots 0..2 whose record byte +0x00 carries bit 0x1
 * while their battlerFlagRecords flag word lacks bit 0x8, and enemy slots 3..10 that
 * checkBattlerInactiveFlag4000 reports available while their enemyStatusFlagsTable flag word lacks bit
 * 0x8. For each such record it allocates the slot, copies the 0x74-byte record
 * image, publishes the record pointer into the entry +0x74 pointer and the
 * 0x1F800044 scratch cell, and clears the entry's queue bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void copyActiveBattlerRecords(void) {
  typedef struct {
    u32 words[29];
  } RecordImage;
  u8 index;
  u32 entry_address;

  index = 0u;
  while (index <= 10u) {
    u8  slot;
    u32 work_ptr;

    if (index < 3u) {
      u32 work_offset;

      work_offset = ((u32)index * 5u) << 6;
      if (((((u8*)partyWorkRecordTable)[work_offset]) & 1u) == 0u ||
          ((battlerFlagRecords[index].flags_00 & 8u) != 0u)) {
        goto advance;
      }
      {
        slot = claimFreeActionSlot(0u, 7u);
        *(RecordImage*)&queuedSlotStoreTable[slot] =
            *(const RecordImage*)((const u8*)partyWorkRecordTable + work_offset);
        entry_address = (u32)slot << 4;
        entry_address -= slot;
        entry_address <<= 3;
        entry_address += (u32)queuedSlotStoreTable;
        work_ptr = (u32)&partyWorkRecordTable[index];
        ((Battle03SlotStore*)entry_address)->ptr_74 = work_ptr;
        D_1F800044 = (Battle03LocalWork*)work_ptr;
      }
    } else {
      u32 work_offset;

      if (checkBattlerInactiveFlag4000(index) != 0u ||
          ((enemyStatusFlagsTable[(u32)index - 3u].word_00 & 8u) != 0u)) {
        goto advance;
      }
      {
        work_offset = ((u32)index - 3u) * 0x118u;
        slot = claimFreeActionSlot(0u, 7u);
        *(RecordImage*)&queuedSlotStoreTable[slot] =
            *(const RecordImage*)((const u8*)enemyReserveRecordsTable + work_offset);
        entry_address = (u32)slot << 4;
        entry_address -= slot;
        entry_address <<= 3;
        entry_address += (u32)queuedSlotStoreTable;
        work_ptr = (u32)&enemyReserveRecordsTable[(u32)index - 3u];
        ((Battle03SlotStore*)entry_address)->ptr_74 = work_ptr;
        D_1F800044 = (Battle03LocalWork*)work_ptr;
      }
    }
    {
      volatile u8* queued_slot_bytes;

      queued_slot_bytes = (volatile u8*)&queuedSlotStoreTable[slot];
      queued_slot_bytes[5] = 7u;
      queued_slot_bytes[6] = 0u;
      queued_slot_bytes[1] = 0u;
      queued_slot_bytes[2] = 0u;
      queued_slot_bytes[0x29] = 3u;
      queued_slot_bytes[0x5c] = 0u;
      queued_slot_bytes[0x5d] = 0u;
      queued_slot_bytes[0x5f] = 0u;
      queued_slot_bytes[0x5e] = 0u;
    }
  advance:
    index += 1u;
  }
}
