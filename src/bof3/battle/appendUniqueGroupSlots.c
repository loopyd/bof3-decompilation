#include "bof3/battle/battle15_internal.h"

/* @source 0x800A7B40
 * @behavior Appends the non-zero bytes of the three-byte group list at
 * 0x800B4EB0 selected by group into the 0x70-offset slot array of the current
 * battler record (0x80145F04 + actingBattlerWorkIndex * 0x140), skipping group bytes that
 * are already present in the first slot slots; returns the resulting slot
 * count, or 9 when all nine slots are occupied.
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 appendUniqueGroupSlots(u8 group, u8 slot)
{
  u32 slotIndex;
  u32 result;
  u32 groupIndex;
  u8* groups;
  u8 i;
  u8 j;
  u8* row;
  u8* slots;

  i = 0;
  groupIndex = group;
  groups = groupSlotTable;
  row = groups + groupIndex * 3u;
  slots = &battleWorkRecordBase[(u32)actingBattlerWorkIndex * 0x140u];

  for (; i < 3u; i++) {
    if (row[i] == 0u) {
      return slot;
    }
    for (j = 0; j < slot; j++) {
      if ((slots + j)[0x70] == row[i]) {
        goto next;
      }
    }
    slotIndex = slot;
    slot++;
    result = 9;
    if (slotIndex == result) {
      goto done;
    }
    (slots + slotIndex)[0x70] = row[i];
  next:
    ;
  }
  result = slot;
done:
  return result;
}
