#include "bof3/ui/commu00_internal.h"

/* @source 0x801EF398
 * @behavior Advances the list-entry count byte at 0x801455C3 once the shared
 *           battle counter has moved far enough past its snapshot at
 *           0x801455BC: returns while the count already reads ten, then, for
 *           each of the eight stride-8 local slots at 0x801457A8/0x801457A9
 *           that carry slot kind four and a zero second byte, walks the
 *           sixty stride-8 active-record entries and sums the container-local
 *           stride-9 byte column at 0x801F2708 over the present entries whose
 *           kind byte equals the slot index plus one, counting them; it returns
 *           when no entry matched. It then reads the counter word at 0x8014502C
 *           and its snapshot at 0x801455BC, requires the fixed requirement of
 *           twenty minus that sum (floored at one) to have elapsed, checks the
 *           village-expansion tier at 0x801455C4 against the gate table entry
 *           for the current count at 0x801F2523, and advances the count byte,
 *           adds the requirement to the snapshot and appends notification kind
 *           6 to the pending queue at 0x80145E60/0x80145E5D.
 * @status partial
 * @match 97.03
 * @residual At +0x140 the increment stays in a0 instead of v0, delaying
 *           the count store until after the snapshot store.
 */
void advanceListEntryCount(void) {
  u32 total;
  u32 count;
  s32 i;
  s32 j;
  s32 k;
  s32 w;
  u32 prev;
  u32 now;
  u8 level;
  u32 kind;
  u32 slot_kind;
  s16 need;

  total = 0;
  count = 0;
  if (listEntryCount >= 10) {
    return;
  }

  i = 0;
  slot_kind = 4;
  j = 0;
  for (; i < 8; i++, j += 8) {
    if (localSlotKindTable[j] == slot_kind && localSlotVariantTable[j] == 0) {
      kind = i + 1;
      w = 0;
      for (k = 0; k < 480; k += 8) {
        if (((volatile u8*)fairyRecords)[k] != 0 && fairyRecordKindTable[k] == kind) {
          total += slotCyanChannelTable[w];
          count++;
        }
        w += 9;
      }
    }
  }

  if ((u8)count == 0) {
    return;
  }

  need = (s16)(20 - total);
  if (need <= 0) {
    need = 1;
  }

  now = D_8014502C;
  prev = listEntrySnapshot;
  if (now - prev < (u32)need) {
    return;
  }

  level = listEntryCount;
  if (villageExpansionTier < listEntryGateTable[level]) {
    return;
  }

  level++;
  listEntryCount = level;
  listEntrySnapshot = prev + need;
  ((u8*)pendingNotificationTable)[pendingQueueAppendIndex * 2] = 6;
  pendingQueueAppendIndex = pendingQueueAppendIndex + 1;
}
