#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D2614
 * @behavior when the EXE-side flag helper testSharedFlagBit reports the
 *           masterEntryFlagTable byte flag as set, stores mode index 5; otherwise, when
 *           masterIndex is 9, starts action 46 through startFrontendAction, writes
 *           the phase byte D_80143BB0 as 2 and stores mode index 6; every
 *           other master index stores mode index 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectMasterEntryMode(void) {
  s32 index;

  if (testSharedFlagBit((u32)&masterEntryFlagTable, masterIndex) != 0) {
    index = 5;
  } else if (masterIndex == 9) {
    startFrontendAction(46);
    D_80143BB0 = 2;
    index = 6;
  } else {
    index = 1;
  }
  modeIndex = index;
}
