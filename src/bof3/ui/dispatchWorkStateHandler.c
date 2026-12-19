#include "bof3/ui/game00_internal.h"

/* @source 0x801ACEBC @behavior dispatches the selected local state handler
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkStateHandler(void)
{
    GameEntry0StateHandler handlers[] = {
        stateRollWorkRoute,
        stateReportInactivePhase,
        stateReportInactiveCue,
        stateResetInactiveWork,
        stateResetPhaseMismatch
    };

    handlers[g_game_work->field_04]();
}
