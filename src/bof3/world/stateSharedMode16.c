#include "bof3/bof3.h"

extern u8 modeAt8014933;

/* @source 0x801F4480
 * @behavior Overlay setter: writes the constant 0x10 to the byte at 0x8014933B.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSharedMode16(void) {
  modeAt8014933 = 0x10;
}
