#include "bof3/ui/game00_internal.h"

/* @behavior Walks the records, advances step bytes and reports whether every record step equals one.
 * @source 0x801BF78C
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 checkWorkRecordReadiness(void) {
  u8* record;
  u8  slot;
  s32 index;
  s32 offset;

  if ((D_80146325 & 0x10) != 0) {
    return 1;
  }
  for (index = 0; index < D_80146254; index++) {
    record = &partyWorkRecordTable[index * 0x140];
    publishedWorkRecordState = record;
    g_game_work = (struct GameWorkArea*)record;
    for (slot = 0; slot < 3; slot++) {
      if (D_80144F5A[slot] == record[0x79]) {
        break;
      }
    }
    if (g_game_work->field_0B == 0) {
      if (stepActiveWorkSequence() != 0) {
        g_game_work->field_0B = 1;
      }
    }
  }
  index = 0;
  if (index < D_80146254) {
    s32 readyStep = 1;
    s32 recordCount = D_80146254;

    offset = 0;
    do {
      if (D_80145E9B[offset] != readyStep) {
        return 0;
      }
      offset += 0x140;
      index++;
    } while (index < recordCount);
  }
  return 1;
}
