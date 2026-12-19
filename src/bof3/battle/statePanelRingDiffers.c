#include "bof3/battle/battle03_internal.h"

/* @source 0x801EA848
 * @behavior Advances the active panel state and raises its update flag when two gate bytes differ.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePanelRingDiffers(void) {
    if (uiRingTail != uiRingHead) {
        ((u8*)battlePanelRoot)[3]++;
        panelRingGuardState = 1;
    }
}
