#include "bof3/battle/battle03_internal.h"

extern int rand(void);

/* @source 0x801DDCB4
 * @behavior Uses the low byte of arg0 to read the counter at local work +0x121
 * for slots below 3 or enemy work +0xFD otherwise. Returns 0 for a zero
 * counter. Returns 1 when rand() % 100 is at most
 * battleCommandEntryTable[counter + 8] for counters 1 and 2, or below
 * 0x4C for larger counters. Otherwise reads the retry index at local
 * work +0xA6 or enemy work +0xB6 and returns whether rand() % 10000 is
 * at most 10000 minus 50 times battleCommandEntryTable[index]. The
 * function does not write either work record.
 * @status exact
 * @match 100
 * @residual none
 */

u8 shouldTriggerBattlerCountdown(u32 arg0) {
  u8  counter;
  s32 roll;
  s32 chance;
  u8 *table;
  u8 *entry;

  if ((arg0 & 0xff) < 3u) {
    counter = partyWorkRecordTable[arg0 & 0xff].unk_121;
  } else {
    counter = enemyReserveRecordsTable[(arg0 & 0xff) - 3u].unk_fd;
  }
  if (counter == 0) {
    return 0u;
  }

  roll = rand() % 100;
  if (counter < 3u) {
    if (roll <= battleCommandEntryTable[counter + 8]) {
      goto trigger;
    }
  } else if (roll < 0x4c) {
trigger:
    return 1u;
  }

  table = battleCommandEntryTable;
  if ((arg0 & 0xff) < 3u) {
    entry = table + FIELD_REF(u8, &partyWorkRecordTable[arg0 & 0xff], 0xa6u);
  } else {
    u32 enemySlot = (arg0 & 0xff) - 3u;

    entry = table + FIELD_REF(u8, (u8*)enemyReserveRecordsTable +
                                  ((enemySlot * 36u - enemySlot) * 8u), 0xb6u);
  }

  chance = 10000 - (s32)*entry * 50;
  return chance >= (s32)(rand() % 10000);
}
