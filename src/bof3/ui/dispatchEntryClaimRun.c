#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D2BE8
 * @behavior dispatches the handler selected by handlerIndexState through the
 * entryClaimRunTable function-pointer table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryClaimRun(void) {
  entryClaimRunTable[handlerIndexState]();
}
