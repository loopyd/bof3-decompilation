#include "bof3/bof3.h"

void clearQueuedSlotState(void);

/* @source 0x801EF328
 * @behavior Thin overlay wrapper: calls the helper at 0x801E5988 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callSharedRoutine(void) {
  clearQueuedSlotState();
}
