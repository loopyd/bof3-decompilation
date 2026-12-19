#include "bof3/battle/battle03_internal.h"

/* @source 0x801E5B8C
 * @behavior Copies the local handler table then dispatches by battle work byte 5.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchLongSlotTable(void)
{
    Battle03SeventyDispatchTable table;

    table = longSlotHandlersTable;
    table.handlers[queuedSlotState->unk_05]();
}
