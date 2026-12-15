#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F5D4
 * @behavior Stores 4 into byte battleState and 0x57 into halfword battleStateCode, then
 * calls resetSelectionApplyInput with argument 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetSelectionWithInput(void) {
  battleState = 4;
  battleStateCode = 0x57;
  resetSelectionApplyInput(0x10);
}
