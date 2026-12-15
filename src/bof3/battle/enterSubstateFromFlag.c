#include "bof3/battle/battle15_internal.h"

/* @behavior Reads byte selectionCursor, clears bytes D_801462E4 and selectionSubstate,
 * stores the original value plus 3 modulo 256 into D_801462E3, and stores the
 * original value with bit 0x80 set into selectionCursor.
 * @source 0x800A4AD0
 * @status exact
 * @match 100.00
 * @residual none
 */
void enterSubstateFromFlag(void) {
  u8 value = selectionCursor;

  D_801462E4 = 0;
  selectionSubstate = 0;
  D_801462E3 = value + 3;
  selectionCursor = value | 0x80;
}
