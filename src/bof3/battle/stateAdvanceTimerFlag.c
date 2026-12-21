#include "bof3/battle/battle03_internal.h"

/* @source 0x801E7778
 * @behavior Clears work flag 0x40 and advances the work countdown word +0x40 by
 * 0x2000; when that word has already reached 0x10000 it instead clears work byte
 * +0x48, clears flag 0x2000 in the flag record selected by work byte +0x05, and
 * clears the queued-slot bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceTimerFlag(void) {
  Battle03LocalWork* work;
  u8 selection;

  battleCurrentLocalWork->flags_00 &= 0xBFu;
  work = battleCurrentLocalWork;
  if (work->unk_40 != 0x10000) {
    work->unk_40 += 0x2000;
    return;
  }
  work->unk_48 = 0;
  selection = battleCurrentLocalWork->unk_05;
  battlerGuardFlagTable[selection].flags_00 &= ~0x2000u;
  clearQueuedSlotState();
}
