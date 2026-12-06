#include "bof3/bof3.h"

u8 func_801665A0(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* @source 0x801F5BAC
 * @behavior Calls external helper func_801665A0 with (1, 71, 1, 0),
 *           discarding its declared u8 result. The helper's purpose and the
 *           argument roles are unverified in this payload, so the wrapper
 *           retains its raw name. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void func_801F5BAC(void) {
  func_801665A0(1, 71, 1, 0);
}
