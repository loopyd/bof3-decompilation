#include "bof3/bof3.h"

extern u8 D_80144F5A; /* @source 0x80144F5A @kind data */
extern u8 scenarioWindowState; /* @source 0x80146865 @kind data */

/* @source 0x801F2F94
 * @behavior Stores zero into the shared byte at 0x80146865 when the byte at
 *           0x80144F5A equals four; otherwise stores one.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSelectPartyContext(void) {
  if (D_80144F5A == 4) {
    scenarioWindowState = 0;
  } else {
    scenarioWindowState = 1;
  }
}
