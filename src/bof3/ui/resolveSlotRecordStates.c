#include "bof3/ui/commu00_internal.h"
#include <stdlib.h>

/* @source 0x801EF784
 * @behavior Resolves the state byte at +2 of every active record owned by a
 *           stride-8 local slot that carries slot kind nine: a record whose
 *           elapsed battle count from its progress anchor word is below six
 *           times the slot argument plus one is marked state one; otherwise a
 *           record still below state two rolls rand() masked to 0..127 and
 *           reduced by 100 above 100 against a chance derived from the
 *           container-local byte column at 0x801F2705 and ten times the slot
 *           argument scale, removing the record and queueing its index with the
 *           0x80 bit through 0x80145E30/0x80145E44 when at least two active
 *           records remain or marking it state three when fewer do, while a
 *           roll at or above the chance compares a second draw against the
 *           three-byte threshold table at 0x801EEC04 indexed by the slot
 *           argument to mark the record state three below the threshold and
 *           state two otherwise; states two and three append notification
 *           kind two with the record index to the pending queue at
 *           0x80145E60/0x80145E61.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resolveSlotRecordStates(void) {
  s8 thresholds[3];
  s8* src;
  s32 slot;
  s32 slot_off;
  s32 arg_off;
  s32 record;
  s32 k;
  s32 w;
  u8* state;
  u8* active;
  u8 chance;
  u8 roll;

  src = slotChanceTable;
  __builtin_memcpy(thresholds, src, sizeof(thresholds));

  slot = 0;
  slot_off = 0;
  for (; slot < 8; slot++, slot_off += 8) {
    if (localSlotKindTable[slot_off] != 9) {
      continue;
    }
    record = 0;
    arg_off = slot_off;
    state = &fairyRecordStateTable[0];
    active = state - 2;
    w = 0;
    k = 0;
    for (; record < 60; state += 8, active += 8, w += 9, record++, k += 8) {
      if (*active == 0 || fairyRecordKindTable[k] != slot + 1) {
        continue;
      }
      if (D_8014502C - *(u32*)(D_801455CC + k) >=
          (u32)((localSlotVariantTable[arg_off] + 1) * 6)) {
        if (*state < 2) {
          chance = (u8)(localSlotVariantTable[arg_off] * 2 + 1) * 10 -
                   slotRedWeightTable[w] * (localSlotVariantTable[arg_off] * 2 + 1);
          roll = rand() & 0x7F;
          if (roll > 100) {
            roll = roll - 100;
          }
          if (chance > roll) {
            if (countActiveRecords() < 2) {
              goto stateThree;
            } else {
              *active = 0;
              removalQueueTable[removalQueueCount] = record | 0x80;
              removalQueueCount = removalQueueCount + 1;
              continue;
            }
          } else {
            roll = rand() & 0x7F;
            if (roll > 100) {
              roll = roll - 100;
            }
            if (roll < ((u8*)thresholds)[localSlotVariantTable[arg_off]]) {
            stateThree:
              *state = 3;
            } else {
              *state = 2;
            }
          }
          ((u8*)pendingNotificationTable)[pendingQueueAppendIndex * 2] = 2;
          ((u8*)D_80145E61)[pendingQueueAppendIndex * 2] = record;
          pendingQueueAppendIndex = pendingQueueAppendIndex + 1;
        }
      } else {
        *state = 1;
      }
    }
  }
}
