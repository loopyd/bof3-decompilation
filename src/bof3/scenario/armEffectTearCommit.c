#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */
void func_801C1630(void);

/* @source 0x801FE0D0
 * @behavior Requests party IDs 1 and 5 after calling armEffectGroup(0, 1, 5, 0)
 * and func_801C1400(0). It passes each ID to tearEffectById and finishes
 * with func_801C1630(). The 22 pointers at 0x801FE48C end just before the
 * null word at 0x801FE4E4. Slot 7 at 0x801FE4A8 holds this address.
 * The four records in dispatchCoordinateLookup only select slots 0 to 3.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffectTearCommit(void) {
  armEffectGroup(0, 1, 5, 0);
  func_801C1400(0);
  tearEffectById(1);
  tearEffectById(5);
  func_801C1630();
}
