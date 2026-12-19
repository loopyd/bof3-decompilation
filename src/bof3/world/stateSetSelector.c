#include "bof3/bof3.h"

extern u8 uiMode;

/* @source 0x801F2F08
 * @behavior Overlay setter: writes the constant 0x22 to the byte at 0x801448EB.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSetSelector(void) {
  uiMode = 0x22;
}
