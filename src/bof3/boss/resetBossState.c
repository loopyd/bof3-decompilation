#include "bof3/bof3.h"

extern u8 battleActionModeState;

/* @source 0x800C20AC
 * @behavior Overlay handler: writes zero to the shared boss state byte at
 * 0x80146375, clearing it, and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetBossState(void) {
  battleActionModeState = 0;
}
