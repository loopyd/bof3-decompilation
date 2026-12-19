#include "bof3/battle/battle15_internal.h"

/* @behavior Reads byte D_801462E4, stores 2 into byte menuArmModeState and 0 into
 * byte menuRaisedFlagState, then stores the previously read value plus 1 modulo 256
 * into D_801462E4.
 * @source 0x800A4C44
 * @status exact
 * @match 100.00
 * @residual none
 */
void armMenuModeCleared(void) {
  u8 *counter = (u8 *)&D_801462E4;
  u8 count = *counter;

  menuArmModeState = 2;
  menuRaisedFlagState = 0;
  *counter = (u8)(count + 1);
}
