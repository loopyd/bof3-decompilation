#include "bof3/bof3.h"

extern u8 D_80146254;

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FDB80
 * @behavior Rearms the overlay effect group for the ids 0, 1 and 2 through
 * armEffectGroup(0, 1, 2, 0) with a0 and a3 zeroed, then clears the shared live
 * work-record count byte D_80146254 with a store of $zero, and finally runs the
 * per-id effect teardown tearEffectById for the ids 0, 1 and 2 in that order. It
 * takes no arguments, returns nothing, and its 0x18-byte frame keeps only $ra
 * across the four calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeConsecutiveTrio(void) {
  armEffectGroup(0, 1, 2, 0);
  D_80146254 = 0;
  tearEffectById(0);
  tearEffectById(1);
  tearEffectById(2);
}
