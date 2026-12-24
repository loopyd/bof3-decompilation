#include "bof3/ui/commu00_internal.h"
#include <stdlib.h>

/* One six-byte band entry of the container-local slot band table at
 * 0x801F2530: the halfword bound the band scan tests, the halfword gate the
 * resolved record's required elapsed battle count must reach, and the halfword
 * success weight the outcome draw scales by the record's stride-9 byte. */
typedef struct SlotOutcomeBand {
  u16 threshold;
  u16 requirement;
  u16 weight;
} SlotOutcomeBand;

/* @source 0x801F2530 @kind table: eight band entries of the local slot outcome
 * draw; the entry one past the last is read when the scan exhausts.
 */
extern SlotOutcomeBand D_801F2530[];

/* @source 0x801455CB @kind unknown: outcome byte at +3 of the stride-8 active
 * records; its high nibble carries the 0x10 armed state and its low nibble
 * selects the per-kind record table. */
extern volatile u8 D_801455CB[];
/* @source 0x80145E61 @kind unknown: second byte of the pending notification
 * queue pair selected by the append counter at 0x80145E5D. */
extern volatile u8 D_80145E61[];

/* The four per-kind record tables the draw selects by the low nibble of the
 * record's outcome byte. Each entry is a byte flag at +0 and a halfword value
 * at a table-specific offset, and the record state byte indexes the table.
 */
/* @source 0x801C8970 @kind table */
extern u8 D_801C8970[];
/* @source 0x801C8974 @kind table */
extern u16 itemRecordValueTable[];
/* @source 0x801C90E9 @kind table */
extern u8 D_801C90E9[];
/* @source 0x801C90F2 @kind table */
extern u16 weaponRecordValueTable[];
/* @source 0x801C98B1 @kind table */
extern u8 D_801C98B1[];
/* @source 0x801C98B8 @kind table */
extern u16 armorRecordValueTable[];
/* @source 0x801C9E89 @kind table */
extern u8 D_801C9E89[];
/* @source 0x801C9E8E @kind table */
extern u16 accessoryRecordValueTable[];

/* @source 0x801EFA50
 * @behavior Resolves the pending battle outcome of every armed local slot
 *           record: it walks the eight stride-8 local record slots at 0x801457A8
 *           carrying slot kind 0xD and, for each, walks the sixty stride-8
 *           active-record entries of 0x801455C8, taking the present entry whose
 *           kind byte equals the slot index plus one and whose +3 outcome byte
 *           carries the 0x10 armed state. The low nibble of that outcome byte
 *           selects one of four per-kind record tables (0x801C8970/0x801C8974,
 *           0x801C90E9/0x801C90F2, 0x801C98B1/0x801C98B8 and
 *           0x801C9E89/0x801C9E8E) and the record state byte indexes it, which
 *           yields a halfword bound and a byte flag; the bound selects the first
 *           of the eight six-byte band entries at 0x801F2530 whose threshold it
 *           does not reach, and the record is skipped unless the shared battle
 *           count at 0x8014502C minus its progress anchor reaches that entry's
 *           requirement. The outcome byte keeps only its low nibble; when the
 *           table flag's bit 3 is set the 0x30 outcome is stored directly, and
 *           otherwise the entry's weight raises a success chance of the weight
 *           plus the weight times the record's stride-9 byte over twenty,
 *           clamped to 0..100 as a signed halfword, which a rand() draw below it
 *           marks with outcome 0x20. A second draw below thirty minus twice that
 *           byte stores outcome 0x40 with record state 0x37, and every other
 *           draw marks outcome 0x30. Each resolved record appends notification
 *           kind 3 and its record index to the pending queue at
 *           0x80145E60/0x80145E61 and advances the queue append byte at
 *           0x80145E5D.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resolveSlotBattleOutcomes(void) {
  u8* cyanChannel;
  u32 elapsedBattles;
  s32 roll;
  s16 chance;
  s32 secondRollThreshold;
  s32 band;
  s32 slot;
  s32 slotOffset;
  s32 record;
  u16 value;
  u16 requiredBattles;
  u16 weight;
  u8 flags;
  u8 tableIndex;
  u8 outcomeState;
  s32 tableKind;
  s32 recordOffset;

  slot = 0;
  slotOffset = 0;
  for (; slot < 8; slot++, slotOffset += 8) {
    if (localSlotKindTable[slotOffset] != 0xD) {
      continue;
    }
    record = 0;
    cyanChannel = slotCyanChannelTable;
    recordOffset = 0;
    for (; record < 60; cyanChannel += 9, record++, recordOffset += 8) {
      if (((volatile u8*)fairyRecords)[recordOffset] == 0) {
        continue;
      }
      if (fairyRecordKindTable[recordOffset] != slot + 1) {
        continue;
      }
      outcomeState = ((u8 *)fairyRecords)[recordOffset + 3];
      if ((outcomeState & 0xF0) != 0x10) {
        continue;
      }
      switch (outcomeState & 0xF) {
      case 0:
        tableIndex = ((volatile u8 *)fairyRecords)[recordOffset + 2];
        value = itemRecordValueTable[tableIndex * 9];
        flags = D_801C8970[tableIndex * 18];
        break;
      case 1:
        tableIndex = ((volatile u8 *)fairyRecords)[recordOffset + 2];
        value = weaponRecordValueTable[tableIndex * 12];
        flags = D_801C90E9[tableIndex * 24];
        break;
      case 2:
        tableIndex = fairyRecordStateTable[recordOffset];
        value = armorRecordValueTable[tableIndex * 11];
        flags = D_801C98B1[tableIndex * 22];
        break;
      default:
        tableIndex = ((volatile u8 *)fairyRecords)[recordOffset + 2];
        value = accessoryRecordValueTable[tableIndex * 10];
        flags = D_801C9E89[tableIndex * 20];
        break;
      }
      band = 0;
      while (band < 8 && D_801F2530[band].threshold < (u32)value) {
        band += 1;
      }
      requiredBattles = D_801F2530[band].requirement;
      elapsedBattles = D_8014502C - *(u32 *)((u8 *)fairyRecords + recordOffset + 4);
      if (elapsedBattles < requiredBattles) {
        continue;
      }
      tableKind = D_801455CB[recordOffset] & 0xF;
      D_801455CB[recordOffset] = tableKind;
      if ((flags & 8) != 0) {
        D_801455CB[recordOffset] = tableKind | 0x30;
      } else {
        weight = D_801F2530[band].weight;
        chance = weight + weight * *cyanChannel / 20;
        chance = (s16)chance < 0 ? 0 : ((s16)chance > 100 ? 100 : chance);
        roll = rand() & 0x7F;
        roll = roll > 100 ? roll - 0x1C : roll;
        if ((s16)chance > (s16)roll) {
          D_801455CB[recordOffset] |= 0x20;
        } else {
          secondRollThreshold = 30 - *cyanChannel * 2;
          roll = rand() & 0x7F;
          roll = roll > 100 ? roll - 0x1C : roll;
          if ((s16)roll >= secondRollThreshold) {
            D_801455CB[recordOffset] |= 0x30;
          } else {
            D_801455CB[recordOffset] = 0x40;
            fairyRecordStateTable[recordOffset] = 0x37;
          }
        }
      }
      ((u8*)pendingNotificationTable)[pendingQueueAppendIndex * 2] = 3;
      ((u8*)D_80145E61)[pendingQueueAppendIndex * 2] = record;
      pendingQueueAppendIndex = pendingQueueAppendIndex + 1;
    }
  }
}
