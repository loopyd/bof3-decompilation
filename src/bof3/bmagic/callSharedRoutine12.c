#include "bof3/bof3.h"

void clearQueuedSlotBytes(void);

/* @source 0x801EF0C4
 * @behavior Thin overlay wrapper: calls the helper at 0x801E5988 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callSharedRoutine(void) {
  clearQueuedSlotBytes();
}
