#include "bof3/bof3.h"

extern u8 frontSelectionState; /* @source 0x80145029 */

void func_80161D20(s32 arg0);

/* @source 0x801F2E9C
 * @behavior Thin overlay wrapper: passes the shared main-RAM byte frontSelectionState,
 * loaded unsigned, as the single argument of the shared helper at 0x80161D20
 * and returns. The load is materialised before the stack frame because the
 * argument is its only consumer. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callSharedArgument(void) {
  func_80161D20(frontSelectionState);
}
