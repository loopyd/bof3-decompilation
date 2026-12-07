#include "bof3/bof3.h"

void dispatchWorkStepHandler2(void);
void dispatchWorkStepHandler3(void);

/* @source 0x801F34A4
 * @behavior Thin overlay wrapper: calls the work-record state-byte-2 dispatcher at 0x801F34CC and the state-byte-3 dispatcher at 0x801F3690 in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callStateDispatchPair(void) {
  dispatchWorkStepHandler2();
  dispatchWorkStepHandler3();
}
