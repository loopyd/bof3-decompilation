#include "bof3/battle/battle03_internal.h"

/* @behavior iterates the three local work records, making each one current and
 * running the shared setup helper on it.
 * @source 0x801DECE0
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupAllLocalWork(void) {
  Battle03LocalWork* battle_work;
  Battle03LocalWork* next_battle_work;

  battle_work = &partyWorkRecordTable;
  publishedWorkRecordState = battle_work;
  D_1F800044 = battle_work;
  dispatchLocalStateTable();

  next_battle_work = battle_work + 1;
  publishedWorkRecordState = next_battle_work;
  D_1F800044 = next_battle_work;
  dispatchLocalStateTable();
  battle_work = next_battle_work + 1;

  publishedWorkRecordState = battle_work;
  D_1F800044 = battle_work;
  dispatchLocalStateTable();
}
