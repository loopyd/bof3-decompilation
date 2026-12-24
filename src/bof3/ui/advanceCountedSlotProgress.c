#include "bof3/ui/commu00_internal.h"

/* @source 0x801EFEA8
 * @behavior Advances the progress byte at +3 of each stride-8 local slot that
 *           carries slot kind eleven: an unset progress byte is seeded to five
 *           and its snapshot word at +4 is set to the shared battle counter at
 *           0x8014502C; when the progress byte is below the village-expansion
 *           cap table entry at 0x801F2560, it counts the present active records
 *           owned by the slot, divides the elapsed counter ticks by six minus
 *           that count, and when the low halfword of the quotient is nonzero
 *           raises the progress byte by the quotient and caps it at the cap
 *           table entry, republishes the slot snapshot, and appends
 *           notification kind one with the index of the first active record
 *           owned by the slot (sixty when none) to the pending queue at
 *           0x80145E60/0x80145E61.
 * @status partial
 * @match 89.93
 * @residual Missing division trap shifts branch targets; kind and offset increments are swapped.
 */
void advanceCountedSlotProgress(void) {
  u8* base;
  u8* slot_snap;
  s32 kind;
  s32 off;
  u32 flags;
  u8 count;
  u32 now;
  u32 prev;
  s16 quotient;
  s32 index;
  s32 k;
  s32 queueOffset;
  s32 recordOffset;
  s32 owner;
  s32 countOwner;

  kind = 1;
  base = (u8*)&D_8014502C;
  slot_snap = base + 0x780;
  off = 0;
  do {
    count = 0;
    if (localSlotKindTable[off] == 11) {
      flags = localSlotFlagsTable[off];
      if (flags == 0) {
        localSlotFlagsTable[off] = 5;
        *(u32*)slot_snap = *(u32*)base;
      } else if (flags < villageTierCapTable[villageExpansionTier]) {
        countOwner = kind;
        for (recordOffset = 0; recordOffset < 480; recordOffset += 8) {
          if (((volatile u8*)fairyRecords)[recordOffset] != 0 &&
              fairyRecordKindTable[recordOffset] == countOwner) {
            count++;
          }
        }
        if (count != 0) {
          now = *(u32*)base;
          prev = *(u32*)slot_snap;
          quotient = (now - prev) / (6 - count);
          if (quotient != 0) {
            localSlotFlagsTable[off] = quotient + localSlotFlagsTable[off];
            if (villageTierCapTable[base[0x598]] <
                (u8)localSlotFlagsTable[off]) {
              localSlotFlagsTable[off] = villageTierCapTable[base[0x598]];
            }
            queueOffset = pendingQueueAppendIndex;
            *(u32*)(D_801457AC + off) = *(u32*)base;
            queueOffset <<= 1;
            pendingNotificationTable[queueOffset] = 1;
            index = 0;
            owner = kind;
            for (k = 0; index < 60; index++, k += 8) {
              if (((volatile u8*)fairyRecords)[k] != 0 &&
                  fairyRecordKindTable[k] == owner) {
                break;
              }
            }
            D_80145E61[pendingQueueAppendIndex << 1] = index;
            pendingQueueAppendIndex = pendingQueueAppendIndex + 1;
          }
        }
      }
    }
    kind++;
    slot_snap += 8;
    off = (kind - 1) * 8;
  } while ((s32)slot_snap < (s32)D_801457EC);
}
