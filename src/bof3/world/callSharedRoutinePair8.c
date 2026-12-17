#include "bof3/bof3.h"

extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */
void func_8014D260(void);

/* @source 0x801F4754
 * @behavior Thin overlay wrapper: calls the helpers at 0x8014D978 and 0x8014D260 in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callSharedRoutinePair(void) {
  advanceFrontWorkSequence();
  func_8014D260();
}
