#include "bof3/battle/battle15_internal.h"

/* @source 0x800B138C
 * @behavior copies the locally owned three-word dispatch table at 0x80096A34,
 * then calls the void(void) entry selected by panel-task state byte +0x03.
 * Original table words are 0x800B13EC, 0x800B14BC, and 0x800B1504.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callPanelStateTable62(void)
{
    BattleSelectionDispatchTable handlers;

    handlers = panelMotionStateTable;
    handlers.handlers[panelTaskRoot->state]();
}
