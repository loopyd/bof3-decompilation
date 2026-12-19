#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D29C8
 * @behavior when the phase byte D_80143BB0 is not 2, starts the selected
 *           master's +8 action through startFrontendAction, writes the phase byte as
 *           2, then advances the handler index handlerIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void prepareNoneOwnedCheck(void) {
  u8* phase = &D_80143BB0;

  if (*phase == 2) {
    return;
  }
  startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 8));
  *phase = 2;
  handlerIndexState = handlerIndexState + 1;
}
