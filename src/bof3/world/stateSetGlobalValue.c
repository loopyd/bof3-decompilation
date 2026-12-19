#include "bof3/bof3.h"

extern u8 uiMode;

/* @source 0x801F2C90
 * @behavior Overlay setter: writes the constant 0x1D to the byte at 0x801448EB.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSetGlobalValue(void) {
  uiMode = 0x1D;
}
