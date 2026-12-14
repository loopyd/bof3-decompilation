#include "bof3/bof3.h"

void clearQueuedSlotState(void);

/* @source 0x801EFABC
 * @behavior Thin overlay wrapper calling the helper at 0x801E5988.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callSharedRoutine2(void) {
  clearQueuedSlotState();
}
