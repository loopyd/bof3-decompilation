#include "bof3/bof3.h"

extern u8 modeAt8014933;

/* @source 0x801F61DC
 * @behavior Overlay setter: writes the constant 0x02 to the byte at 0x8014933B.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSharedMode2(void) {
  modeAt8014933 = 0x02;
}
