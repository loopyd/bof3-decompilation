#include "bof3/ui/game00_internal.h"

/* @source 0x801AD35C
 * @behavior Dispatches the work mode through a two-entry local handler table.
 * @status exact
 * @match 100.00
 * @residual none
 */

void NO_SIBLING_CALLS dispatchWorkModePair(void)
{
    GameEntry0StateHandler handlers[2] = {
        func_801AD3B4,
        stateResetInactiveWork
    };
    handlers[g_game_work->field_04]();
}
