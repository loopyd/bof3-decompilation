#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D26C4
 * @behavior passes masterBaseFlagTable and masterIndex to the EXE-side flag helper
 *           setSharedFlagBit, starts the selected master's unoffset action
 *           through startFrontendAction, writes the phase byte D_80143BB0 as 2,
 *           then advances the handler index handlerIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void startMasterBaseAction(void) {
  setSharedFlagBit(&masterBaseFlagTable, masterIndex);
  startFrontendAction((s16)masterActionBaseTable[masterIndex]);
  D_80143BB0 = 2;
  handlerIndexState = handlerIndexState + 1;
}
