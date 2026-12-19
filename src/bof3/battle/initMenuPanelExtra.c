#include "bof3/battle/battle15_internal.h"

/* @behavior Initializes battle menu state 0x15 and advances its update counter.
 * @source 0x800A50B8
 * @status exact
 * @match 100.00
 * @residual none
 */
void initMenuPanelExtra(void) {
  u8 *counter;
  u8 count;

  func_80158DB8(0x15, 5);
  panelCursorXState = 0x142;
  panelColumnCountState = 0;
  menuArmModeState = 0;
  panelCursorYState = 0x3f;
  counter = (u8 *)&D_801462E4;
  count = *counter;
  panelPresetStepState = 2;
  *counter = (u8)(count + 1);
}
