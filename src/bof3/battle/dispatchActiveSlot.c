#include "bof3/battle/battle03_internal.h"

/* @behavior copies the active-slot table-0 handlers to a local stack table, then
 * dispatches through the current queued-slot byte `5` selector.
 * @source 0x801E5AF4
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchActiveSlot(void) {
  Battle03NineteenDispatchTable table;

  table = activeSlotHandlersTable;
  table.handlers[queuedSlotState->unk_05]();
}
