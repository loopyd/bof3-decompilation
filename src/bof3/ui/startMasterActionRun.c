#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D27C8
 * @behavior starts the selected master's +5 action through startFrontendAction,
 *           writes the phase byte at 0x80143BB0 as 2, then advances the
 *           handler index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void startMasterActionRun(void) {
  startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 5));
  D_80143BB0 = 2;
  handlerIndexState = handlerIndexState + 1;
}
