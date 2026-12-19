#include "bof3/battle/battle15_internal.h"

/* @behavior Stores 4 into byte panelPresetStepState, 2 into byte panelTransitionModeState, 3 into
 * byte D_801462E3 and 2 into byte D_801462E4.
 * @source 0x800A6870
 * @status exact
 * @match 100.00
 * @residual none
 */
void presetPanelState(void) {
  panelPresetStepState = 4;
  panelTransitionModeState = 2;
  D_801462E3 = 3;
  D_801462E4 = 2;
}
