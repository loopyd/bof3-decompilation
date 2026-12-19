#include "bof3/battle/battle15_internal.h"

/* @source 0x800B01F0
 * @behavior copies the three local handlers at 0x800969F8, then dispatches
 * by the panel-task state byte at offset 0x03.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callPanelStateTable69(void)
{
    BattleSelectionDispatchTable handlers;

    handlers = panelHorizontalStepTable;
    handlers.handlers[panelTaskRoot->state]();
}
