#include "bof3/bof3.h"

extern u8 D_80146254;

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801F6D04
 * @behavior Calls armEffectGroup(0, 3, 4, 0), clears the party count
 * at 0x80146254 and requests party IDs 0, 3 and 4 through tearEffectById.
 * Its pointer at 0x801F6D80 occupies slot 1 of the record callback table
 * at 0x801F6D7C, five words from the progress table base at 0x801F6D6C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetWorkRecords(void) {
  armEffectGroup(0, 3, 4, 0);
  D_80146254 = 0;
  tearEffectById(0);
  tearEffectById(3);
  tearEffectById(4);
}
