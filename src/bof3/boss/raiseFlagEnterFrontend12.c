#include "bof3/bof3.h"

extern u16 battleFlagsState;
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */

/* @source 0x800C2B2C
 * @behavior Raises bit 0x2 of the shared battle flag halfword at 0x801462E8,
 * then requests frontend mode 4 through setFrontLocalMode (FrontendSetMode); it
 * reads and writes no other state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void raiseFlagEnterFrontend1(void) {
  u16* flags;

  flags = &battleFlagsState;
  *flags |= 2;
  setFrontLocalMode(4);
}
