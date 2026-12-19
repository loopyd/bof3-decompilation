#include "bof3/bof3.h"

extern u8 modeAt8014933;

/* @source 0x801F446C
 * @behavior Overlay setter: writes the constant 0x01 to the byte at 0x8014933B.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSharedMode1(void) {
  modeAt8014933 = 0x01;
}
