#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D2688
 * @behavior dispatches the handler selected by handlerIndexState through the
 * masterBaseStepTable function-pointer table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchMasterBaseStep(void) {
  masterBaseStepTable[handlerIndexState]();
}
