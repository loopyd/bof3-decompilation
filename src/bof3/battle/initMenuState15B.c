#include "bof3/battle/battle15_internal.h"

/* @behavior Initializes battle menu state 0x15 and advances its update counter.
 * @source 0x800A5DE0
 * @status exact
 * @match 100.00
 * @residual none
 */
void initMenuState15B(void) {
  u8 *counter;
  u8 count;

  func_80158DB8(0x15, 5);
  panelCursorXState = -190;
  panelCursorYState = 0x3f;
  panelColumnCountState = 0;
  menuArmModeState = 0;
  menuRaisedFlagState = 1;
  counter = (u8 *)&D_801462E4;
  count = *counter;
  panelTransitionModeState = 2;
  *counter = (u8)(count + 1);
}
