#include "bof3/battle/battle03_internal.h"

/* @behavior dispatches the queued-slot selected handler from the local three-entry table.
 * @source 0x801E63C0
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSlotTiles(void) {
  Battle03DispatchTable handlers;

  handlers = slotTilesHandlersTable;
  handlers.handlers[((volatile u8*)queuedSlotState)[1]]();
}
