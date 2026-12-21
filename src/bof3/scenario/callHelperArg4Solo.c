#include "bof3/bof3.h"

void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FE224
 * @behavior Thin overlay wrapper calling the helper at 0x801C187C with one constant argument.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callHelperArg4Solo(void) {
  tearEffectById(4);
}
