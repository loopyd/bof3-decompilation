#include "bof3/ui/commu00_internal.h"

/* @source 0x801EF52C
 * @behavior Advances the progress byte at +3 of each stride-8 local slot that
 *           carries slot kind five: an unset progress byte is seeded to one and
 *           its snapshot word at +4 is set to the shared battle counter at
 *           0x8014502C; a progress byte of eleven or more is left alone;
 *           otherwise it sums the stride-9 byte column at 0x801F2707 over the
 *           present active records owned by the slot, derives the required
 *           elapsed count from six times the slot +2 byte minus that sum plus
 *           twelve (floored at five), divides the elapsed counter ticks by that
 *           requirement, raises the progress byte by the quotient and caps it
 *           at the village-expansion tier plus four, republishes the slot
 *           snapshot, and appends notification kind zero with the index of the
 *           first active record owned by the slot (sixty when none) to the
 *           pending queue at 0x80145E60/0x80145E61.
 * @status partial
 * @match 91.33
 * @residual Missing unsigned division trap shifts branch targets by twelve bytes.
 */
void advanceWeightedSlotProgress(void) {
  u8* base;
  u8* slot_snap;
  s32 kind;
  s32 off;
  s32 nextOffset;
  u32 arg;
  u32 count;
  u32 total;
  u32 flags;
  u32 progressTicks;
  u32 prev;
  s32 queueOffset;
  s32 index;
  s32 k;
  s32 owner;
  s32 recordOffset;
  s32 countOwner;
  s32 w;
  s16 threshold;

  kind = 1;
  base = (u8*)&D_8014502C;
  slot_snap = base + 0x780;
  off = 0;
  do {
    total = 0;
    count = 0;
    if (localSlotKindTable[off] == 5) {
      flags = localSlotFlagsTable[off];
      if (flags == 0) {
        localSlotFlagsTable[off] = 1;
        *(u32*)slot_snap = *(u32*)base;
      } else if (flags < 11) {
        countOwner = kind;
        w = 0;
        for (recordOffset = 0; recordOffset < 480; recordOffset += 8) {
          if (((volatile u8*)fairyRecords)[recordOffset] != 0 &&
              fairyRecordKindTable[recordOffset] == countOwner) {
            total += D_801F2707[w];
            count++;
          }
          w += 9;
        }
        if ((u8)count != 0) {
          progressTicks = *(u32*)base;
          prev = *(u32*)slot_snap;
          progressTicks -= prev;
          arg = slotPairValueTable[off];
          threshold = (s16)(arg * 6 - (total - 12));
          if (threshold < 5) {
            threshold = 5;
          }
          progressTicks /= (u32)threshold;
          threshold = base[0x598] + 4;
          if (progressTicks != 0) {
            if (localSlotFlagsTable[off] < threshold) {
              localSlotFlagsTable[off] = localSlotFlagsTable[off] + progressTicks;
              if (threshold < (u8)localSlotFlagsTable[off]) {
                localSlotFlagsTable[off] = threshold;
              }
              queueOffset = pendingQueueAppendIndex * 2;
              *(u32*)(D_801457AC + off) = *(u32*)base;
              pendingNotificationTable[queueOffset] = 0;
              index = 0;
              owner = kind;
              for (k = 0; index < 60; index++, k += 8) {
                if (((volatile u8*)fairyRecords)[k] != 0 &&
                    fairyRecordKindTable[k] == owner) {
                  break;
                }
              }
              queueOffset = pendingQueueAppendIndex * 2;
              D_80145E61[queueOffset] = index;
              pendingQueueAppendIndex = pendingQueueAppendIndex + 1;
            }
          }
        }
      }
    }
    nextOffset = off + 8;
    kind++;
    slot_snap += 8;
    off = nextOffset;
  } while ((s32)slot_snap < (s32)D_801457EC);
}
