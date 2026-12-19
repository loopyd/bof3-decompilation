#include "bof3/ui/game00_internal.h"

/* @kind table */
extern GameEntry0StateHandler mainStateHandlerTable[];

/* @behavior dispatches through the handler table at mainStateHandlerTable using the
 * u8 main state machine index at mainHandlerIndexState.
 * @source 0x801C5838
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchMainStateHandler(void) {
  mainStateHandlerTable[mainHandlerIndexState]();
}
