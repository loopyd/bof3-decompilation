#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800ACF80
 * @behavior Clear five leading state bytes in each of eight battle records.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearBattleRecordPrefix(void)
{
  u8 i;

  for (i = 0; i < 8; i++) {
    enemyReserveRecordsTable[i].unk_00 = 0;
    enemyReserveRecordsTable[i].unk_01 = 0;
    enemyReserveRecordsTable[i].unk_02 = 0;
    enemyReserveRecordsTable[i].unk_03 = 0;
    enemyReserveRecordsTable[i].unk_04 = 0;
  }
}
