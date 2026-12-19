#include "bof3/battle/battle03_internal.h"

/* @source 0x801E949C
 * @behavior Calls drawBattleCommandStrip with selectedActorIndexState when commandStripGateState is
 * zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callD8450WhenIdle(void)
{
    if (commandStripGateState == 0) {
        drawBattleCommandStrip(selectedActorIndexState);
    }
}
