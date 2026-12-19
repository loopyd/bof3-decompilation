#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D3924
 * @behavior dispatches the handler selected by handlerIndexState from the
 * entryConfirmStepTable table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryConfirmStep(void) { entryConfirmStepTable[handlerIndexState](); }
