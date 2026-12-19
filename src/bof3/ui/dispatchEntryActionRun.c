#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D278C
 * @behavior dispatches the handler selected by handlerIndexState through the
 * entryActionRunTable function-pointer table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryActionRun(void) {
  entryActionRunTable[handlerIndexState]();
}
