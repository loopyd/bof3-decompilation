#include "bof3/bof3.h"

void dispatchStateStep(void);
void func_801F35C0(void);

/* @source 0x801F33D4
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F33FC and 0x801F35C0 in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void invokeLocalHandlerPair(void) {
  dispatchStateStep();
  func_801F35C0();
}
