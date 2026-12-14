#include "bof3/bof3.h"

extern u8 D_80146254;

void func_80166E88(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801C187C(s32 arg0);

/* @source 0x801F6D68
 * @behavior Calls func_80166E88(0, 3, 4, 0), clears the party count
 * at 0x80146254 and requests party IDs 0, 3 and 4 through func_801C187C.
 * Its pointer at 0x801F6DE4 occupies slot 1 of the record callback table
 * at 0x801F6DE0, five words from the progress table base at 0x801F6DD0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetWorkRecords(void) {
  func_80166E88(0, 3, 4, 0);
  D_80146254 = 0;
  func_801C187C(0);
  func_801C187C(3);
  func_801C187C(4);
}
