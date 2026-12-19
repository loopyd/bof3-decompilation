#include "bof3/battle/battle15_internal.h"

/* @behavior Initializes battle menu state 0x13 and advances its update counter.
 * @source 0x800A602C
 * @status exact
 * @match 100.00
 * @residual none
 */
void initMenuPanelPreset(void) {
  u8 *counter;
  u8 count;

  panelPresetStepState = 3;
  func_80158DB8(0x13, 5);
  selectionPanelModeState = 4;
  panelTransitionModeState = 0;
  panelModeCodeState = 0x15b;
  counter = (u8 *)&D_801462E4;
  count = *counter;
  panelOriginYState = 0x3f;
  gridTargetRowState = 0;
  gridTargetColumnState = 0;
  *counter = (u8)(count + 1);
}
