#include "bof3/bof3.h"

void callWorkStepTable2(void);
void callWorkStepTable3(void);

/* @source 0x801F34A0
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F34C8 and 0x801F368C in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchAdvanceStates(void) {
  callWorkStepTable2();
  callWorkStepTable3();
}
