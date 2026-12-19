#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D2738
 * @behavior when the phase byte D_80143BB0 is not 2, passes masterEntryFlagTable and
 *           masterIndex to the EXE-side flag helper setSharedFlagBit, sets
 *           modeIndex to 3, then clears the handler index handlerIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void enterEntryClaimMode(void) {
  if (D_80143BB0 == 2) {
    return;
  }
  setSharedFlagBit(&masterEntryFlagTable, masterIndex);
  modeIndex = 3;
  handlerIndexState = 0;
}
