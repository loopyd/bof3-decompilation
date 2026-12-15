#include "bof3/battle/battle15_internal.h"

/* @source 0x800B0180
 * @behavior copies the five local handlers at 0x800969E4, then dispatches
 * by the panel-task state byte at offset 0x02.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callPanelTaskTable69(void)
{
    BattlePanelTaskDispatchTable handlers;

    handlers = panelDispatchHandlers;
    handlers.handlers[panelTaskRoot->unk_00[2]]();
}
