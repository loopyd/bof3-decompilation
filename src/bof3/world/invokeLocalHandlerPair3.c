#include "bof3/bof3.h"

void callWorkStepTable(void);
void callWorkStepTable2(void);

/* @source 0x801F4004
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F402C and 0x801F41F0 in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void invokeLocalHandlerPair3(void) {
  callWorkStepTable();
  callWorkStepTable2();
}
