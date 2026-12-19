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
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceCountedSlotProgress(void) {
  u8* base;
  u8* slot_snap;
  s32 kind;
  s32 off;
  u32 flags;
  u32 count;
  u32 now;
  u32 prev;
  u32 quotient;
  u32 index;
  s32 k;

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
        for (k = 0; k < 480; k += 8) {
          if (((volatile u8*)fairyRecords)[k] != 0 && fairyRecordKindTable[k] == kind) {
            count++;
          }
        }
        if ((u8)count != 0) {
          now = *(u32*)base;
          prev = *(u32*)slot_snap;
          quotient = (now - prev) / (6 - count);
          if ((u16)quotient != 0) {
            localSlotFlagsTable[off] = localSlotFlagsTable[off] + quotient;
            if (villageTierCapTable[villageExpansionTier] <
                (u8)localSlotFlagsTable[off]) {
              localSlotFlagsTable[off] = villageTierCapTable[villageExpansionTier];
            }
            *(u32*)(D_801457AC + off) = *(u32*)base;
            pendingNotificationTable[pendingQueueAppendIndex * 2] = 1;
            index = 0;
            for (k = 0; index < 60; index++, k += 8) {
              if (((volatile u8*)fairyRecords)[k] != 0 &&
                  fairyRecordKindTable[k] == kind) {
                break;
              }
            }
            D_80145E61[pendingQueueAppendIndex * 2] = index;
            pendingQueueAppendIndex = pendingQueueAppendIndex + 1;
          }
        }
      }
    }
    kind++;
    off += 8;
    slot_snap += 8;
  } while ((s32)slot_snap < (s32)D_801457EC);
}
