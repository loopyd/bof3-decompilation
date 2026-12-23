#include "bof3/battle/battle03_internal.h"

/* @source 0x801EA894
 * @behavior Raises the panel update flag, then advances the panel state: when the
 * state halfword at +0x6 is 0x12 it increments byte +0x3, otherwise it adds 8 to
 * the state; finally it redispatches the panel handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advancePanelFlaggedDraw(void) {
    PanelTask* panel = battlePanelRoot;
    s16 state;

    panelRingGuardState = 1;
    state = (s16)panel->field_06;
    if (state == 0x12) {
        panel->state++;
    } else {
        panel->field_06 = state + 8;
    }
    drawPanelRingPrim();
}
