#include "bof3/battle/battle03_internal.h"

/* @source 0x801E9074
 * @behavior copies the eight-handler local dispatch table to the stack and
 * invokes the entry selected by battle state byte +0x02.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPanelState(void)
{
    Battle03EightDispatchTable handlers;

    handlers = panelStateHandlersTable;
    handlers.handlers[((u8*)battlePanelRoot)[2]]();
}
