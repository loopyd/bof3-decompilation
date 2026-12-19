#include "bof3/battle/battle03_internal.h"

/* @behavior dispatches the queued-slot selected handler from the local three-entry table.
 * Table bytes at 0x801D0F2C are 0x801E6990, 0x801E69C0, and 0x801E6A54;
 * each target consumes no incoming argument, so the local ABI is void(void).
 * @source 0x801E6930
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSlotColors(void) {
  Battle03DispatchTable handlers;

  handlers = slotColorsHandlersTable;
  handlers.handlers[((volatile u8*)queuedSlotState)[1]]();
}
