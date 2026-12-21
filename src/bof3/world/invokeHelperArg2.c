#include "bof3/bof3.h"

void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801F3FBC
 * @behavior Thin overlay wrapper calling the helper at 0x8015D71C with one constant argument.
 * @status exact
 * @match 100.00
 * @residual none
 */
void invokeHelperArg(void) {
  requestResourceSelector(513);
}
