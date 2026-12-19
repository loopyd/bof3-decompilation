#include "bof3/ui/commu00_internal.h"

/* @source 0x801EF52C
 * @behavior Advances the progress byte at +3 of each stride-8 local slot that
 *           carries slot kind five: an unset progress byte is seeded to one and
 *           its snapshot word at +4 is set to the shared battle counter at
 *           0x8014502C; a progress byte of eleven or more is left alone;
 *           otherwise it sums the stride-9 byte column at 0x801F2707 over the
 *           present active records owned by the slot, derives the required
 *           elapsed count from six times the slot +2 byte minus that sum minus
 *           twelve (floored at five), divides the elapsed counter ticks by that
 *           requirement, raises the progress byte by the quotient and caps it
 *           at the village-expansion tier plus four, republishes the slot
 *           snapshot, and appends notification kind zero with the index of the
 *           first active record owned by the slot (sixty when none) to the
 *           pending queue at 0x80145E60/0x80145E61.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceWeightedSlotProgress(void) {
  u8* base;
  u8* slot_snap;
  s32 kind;
  s32 off;
  u32 arg;
  u32 count;
  u32 total;
  u32 flags;
  s32 cap;
  u32 now;
  u32 prev;
  u32 quotient;
  u32 index;
  s32 k;
  s32 w;
  s16 need;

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
        w = 0;
        for (k = 0; k < 480; k += 8) {
          if (((volatile u8*)fairyRecords)[k] != 0 && fairyRecordKindTable[k] == kind) {
            total += D_801F2707[w];
            count++;
          }
          w += 9;
        }
        if ((u8)count != 0) {
          now = *(u32*)base;
          prev = *(u32*)slot_snap;
          arg = slotPairValueTable[off];
          need = (s16)(arg * 6 - (total - 12));
          if (need < 5) {
            need = 5;
          }
          quotient = (now - prev) / (u32)need;
          cap = base[0x598] + 4;
          if (quotient != 0) {
            if (localSlotFlagsTable[off] < cap) {
              localSlotFlagsTable[off] = localSlotFlagsTable[off] + quotient;
              if (cap < (u8)localSlotFlagsTable[off]) {
                localSlotFlagsTable[off] = cap;
              }
              *(u32*)(D_801457AC + off) = *(u32*)base;
              pendingNotificationTable[pendingQueueAppendIndex * 2] = 0;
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
    }
    kind++;
    off += 8;
    slot_snap += 8;
  } while ((s32)slot_snap < (s32)D_801457EC);
}
