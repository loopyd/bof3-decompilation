#include "bof3/bof3.h"

void dispatchMarkerRun(void);
void dispatchGatedRun(void);

/* @source 0x801F3364
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F338C and 0x801F3550 in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchAdvanceStates(void) {
  dispatchMarkerRun();
  dispatchGatedRun();
}
