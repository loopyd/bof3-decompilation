#include "bof3/bof3.h"

extern u16 counter1;
extern u8 D_80149333;

/* @source 0x801F51E4
 * @behavior Overlay setter: clears the halfword at 0x80149328 and writes the constant 0x02 to the byte at 0x80149333.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearCounterB(void) {
  counter1 = 0;
  D_80149333 = 0x02;
}
