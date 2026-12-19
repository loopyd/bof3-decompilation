#include "bof3/battle/battle15_internal.h"

/* @behavior Stores 2 into byte menuArmModeState, reads byte D_801462E4, stores 1
 * into byte menuRaisedFlagState, then stores the previously read value plus 1 modulo
 * 256 into D_801462E4.
 * @source 0x800A59E8
 * @status exact
 * @match 100.00
 * @residual none
 */
void armMenuModeRaised(void) {
  u8 *counter = (u8 *)&D_801462E4;
  u8 value;

  menuArmModeState = 2;
  value = *counter;
  menuRaisedFlagState = 1;
  *counter = value + 1;
}
