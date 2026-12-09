#include "bof3/bof3.h"

void dispatchMarkerRun(void);
void dispatchGatedRun(void);

/* @source 0x801F3410
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F3438 and 0x801F35FC in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchAdvanceStates(void) {
  dispatchMarkerRun();
  dispatchGatedRun();
}
