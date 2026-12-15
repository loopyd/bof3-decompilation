#include "bof3/battle/battle15_internal.h"

/* @source 0x8009A590
 * @behavior dispatches the battle selection handler indexed by D_801462E4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSlotInitialization(void) {
  slotInitHandlerTable[D_801462E4]();
}
