#include "bof3/battle/battle03_internal.h"

typedef struct Battle03GroupQueueEntry {
  s16 value;
  u16 index;
} Battle03GroupQueueEntry;

/* @source 0x801DA7D4
 * @behavior Rebuilds the pending group queue from the eligible battler slots:
 * it sums the enemy slot values at `enemyThresholdValues[index - 3]` and keeps the largest
 * one for the slots 3..10 that pass the 0x801EB734 flag-word bit 0x8000, then
 * collects the eligible local slots 0..2 (values at `partyRankingValueTable`) into a stack
 * list ordered by descending value, clears the three bytes of `groupQueueTable`
 * to the 0xFF empty marker, resets `groupQueueCursor` and appends the
 * still-eligible slot numbers to the queue.
 * @status partial
 * @match 90.82
 * @residual 178/196 instructions match at 784 bytes. The original saves s3
 * at 52(sp) at +0x00c. The compiler drops the unused sum, keeps the maximum
 * in s2 and inverts the sort predicate before the group count copy.
 */
void rebuildPendingGroupQueue(void) {
  Battle03GroupQueueEntry entries[4];
  u16 total;
  u16 maximum;
  u8  count;
  u8  index;
  u8  groupCount;
  int needsSort;
  u8* queuePosition;
  s8* cursor;

  total = 0u;
  maximum = 0u;
  index = 3u;
  while (index < 0x0bu) {
    if ((flaggedActorMode == 0u) ||
        ((enemyStatusFlagsTable[index - 3u].word_00 & 0x8000u) != 0u)) {
      u16 value;

      if (isBattlerActorEligible(index) != 0u) {
        value = enemyThresholdValues[index - 3u].half_00;
        total += value;
        if (maximum < value) {
          maximum = value;
        }
      }
    }
    index += 1u;
  }
  count = 0u;
  index = 0u;
  while (index < 3u) {
    if ((flaggedActorMode == 0u) ||
        ((battlerFlagRecords[index].flags_00 & 0x8000u) != 0u)) {
      if (isStrictActorCandidate(index) != 0u) {
        Battle03GroupQueueEntry* entry;

        entry = &entries[count];
        entry->value = partyRankingValueTable[index].half_00;
        entry->index = index;
        count += 1u;
      }
    }
    index += 1u;
  }

  needsSort = count > 1u;
  groupCount = count;
  if (needsSort) {
    count = 0u;
    while (count < groupCount - 1) {
      index = count + 1u;
      while (index < groupCount) {
        if (entries[count].value < entries[index].value) {
          Battle03GroupQueueEntry temp;

          temp = entries[count];
          entries[count] = entries[index];
          entries[index] = temp;
        }
        index += 1u;
      }
      count += 1u;
    }
  }

  index = 0u;
  while (index < 3u) {
    groupQueueTable[index] = 0xffu;
    index += 1u;
  }

  queuePosition = &groupQueueCursor;
  *queuePosition = 0;

  index = 0u;
  while (index < groupCount) {
    if (isStrictActorCandidate((u8)entries[index].index) != 0u) {
      cursor = (s8*)&groupQueueCursor;
      groupQueueTable[*cursor] = entries[index].index;
      *(u8*)cursor = *(u8*)cursor + 1;
    }
    index += 1u;
  }
}
