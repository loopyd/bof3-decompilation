#include "bof3/ui/game00_internal.h"

/* @behavior Publishes every active work record at publishedWorkRecordState and the scratch work pointer and runs advanceFrontWorkSequence for each.
 * @source 0x801BFAC4
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceWorkRecordsSequence(void) {
  s32 i;

  for (i = 0; i < D_80146254; i++) {
    publishedWorkRecordState = &partyWorkRecordTable[i * 0x140];
    g_game_work = (struct GameWorkArea*)&partyWorkRecordTable[i * 0x140];
    advanceFrontWorkSequence();
  }
}
