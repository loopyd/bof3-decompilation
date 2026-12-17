#include "bof3/bof3.h"

extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801CE610
 * @behavior Thin overlay wrapper: calls the helper at 0x8014D978 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void invokeSharedHelper(void) {
  advanceFrontWorkSequence();
}
