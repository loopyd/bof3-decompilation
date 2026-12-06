#include "bof3/bof3.h"

extern u8 D_8014933B;

void func_8015DF18(u16 cue);

/* @source 0x801F5A84
 * @behavior Stores 0 in the shared byte at 0x8014933B, then calls
 *           func_8015DF18 with 0x202. The shared byte's finer role and the
 *           callee's purpose are unverified here; inherited cue vocabulary
 *           is not role proof. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearSharedCall(void) {
  D_8014933B = 0;
  func_8015DF18(0x202);
}
