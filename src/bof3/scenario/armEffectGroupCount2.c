#include "bof3/bof3.h"

extern u8 D_80146254;

void func_80166E88(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C187C(s32 arg0);

/* @source 0x801FDB34
 * @behavior Entry of this overlay's three-word handler run that re-arms the
 * overlay effect group for the ids 0, 1 and 5 through func_80166E88(0, 1, 5,
 * 0) with a0 and a3 zeroed, then clears the shared live work-record count byte
 * D_80146254 with a store of $zero, and finally runs the per-id effect teardown
 * func_801C187C for the ids 0, 1 and 5 in that order. It takes no arguments,
 * returns nothing, and its 0x18-byte frame keeps only $ra across the four
 * calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffectGroupCount(void) {
  func_80166E88(0, 1, 5, 0);
  D_80146254 = 0;
  func_801C187C(0);
  func_801C187C(1);
  func_801C187C(5);
}
