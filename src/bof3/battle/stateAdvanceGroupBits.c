#include "bof3/battle/battle03_internal.h"

/* @source 0x801E6D28
 * @behavior Returns when the 0x801462E8 halfword carries bit 0x400 and the
 * current work record byte +5 already equals the global byte 0x80146374.
 * Otherwise it reads the status halfword of the record named by that byte --
 * local work +0x80 below three, enemy work +0x82 (index - 3) at or above three
 * -- returns when checkBattlerInactiveFlag4000 reports that record unavailable, and otherwise
 * increments scratchpad byte +1 of the object published at 0x1F800044 while the
 * record's 0x58 group bits are set.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceGroupBits(void) {
  Battle03LocalWork* work;
  u16 gate;
  u16 status;

  gate = BATTLE_GLOBAL_HALF_62E8;
  if ((gate & 0x400u) != 0u) {
    if (battleCurrentLocalWork->unk_05 == actingBattlerIndex) {
      return;
    }
  }

  /* The original loads byte +5 once and reuses it for the range test and both
   * checkBattlerInactiveFlag4000 arguments; the volatile record view emits an extra `andi 0xff`
   * argument conversion, so the record is read through a non-volatile view. */
  work = (Battle03LocalWork*)(void*)battleCurrentLocalWork;
  if (work->unk_05 < 3u) {
    if (checkBattlerInactiveFlag4000(work->unk_05) != 0u) {
      return;
    }
    status = partyWorkRecordTable[battleCurrentLocalWork->unk_05].unk_80 & 0x58u;
  } else {
    if (checkBattlerInactiveFlag4000(work->unk_05) != 0u) {
      return;
    }
    status = enemyReserveRecordsTable[battleCurrentLocalWork->unk_05 - 3u].unk_82 & 0x58u;
  }

  if (status != 0u) {
    SPAD_PTR_SLOT(u8, 0x44u)[1]++;
  }
}
