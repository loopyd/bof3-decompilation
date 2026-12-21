#include "bof3/battle/battle03_internal.h"

/* @behavior sets the selected local record flag, advances its state, and moves
 * the shared battle work counter forward.
 * @source 0x801E7888
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceFlagRecordCounter(void) {
  u8* work;
  u8  selection;

  selection = battleCurrentLocalWork->unk_05;
  battlerGuardFlagTable[selection].flags_00 |= 0x2000u;
  battleCurrentLocalWork->unk_48 = 2u;
  work = (u8*)battleWork;
  work[1]++;
}
