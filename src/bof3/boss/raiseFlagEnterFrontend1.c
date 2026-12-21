#include "bof3/bof3.h"

extern u16 battleFlagsState; /* @source 0x801462E8 */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */

/* @source 0x800C1C3C
 * @behavior Raises bit 0x2 of the shared battle flag halfword at 0x801462E8,
 * then requests frontend mode 4 through setFrontLocalMode (FrontendSetMode); it
 * reads and writes no other state. This overlay installs the function into the
 * second shared battle hook slot (0x801463A8) from
 * publishBattleHooks35, so the battle step reaches it by
 * jalr through that slot; no in-payload jal targets it.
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
