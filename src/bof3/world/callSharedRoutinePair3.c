#include "bof3/world/area01613_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801F4740
 * @behavior Calls the shared helpers `advanceFrontWorkSequence` and `func_8014D260` with no
 * arguments in that order, ignores both results, and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callSharedRoutinePair(void) {
  advanceFrontWorkSequence();
  func_8014D260();
}
