#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D282C
 * @behavior when the phase byte D_80143BB0 is not 2, starts the selected
 *           master's +6 action through startFrontendAction, writes the phase byte as
 *           2, then advances the handler index handlerIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void prepareAllOwnedCheck(void) {
  u8* phase = &D_80143BB0;

  if (*phase == 2) {
    return;
  }
  startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 6));
  *phase = 2;
  handlerIndexState = handlerIndexState + 1;
}
