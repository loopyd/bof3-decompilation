#include "bof3/battle/battle03_internal.h"

/* @source 0x801E5C1C
 * @behavior copies the eight-handler local dispatch table to the stack and
 * invokes the entry selected by queued-slot byte +0x05.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callQueuedSlotHandler(void)
{
    Battle03EightDispatchTable handlers;

    handlers = queuedSlotHandlersTable;
    handlers.handlers[queuedSlotState->unk_05]();
}
