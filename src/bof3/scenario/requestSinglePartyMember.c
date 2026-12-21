#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FD404
 * @behavior Overlay handler reached only indirectly (no in-image `jal` targets
 * it): it first re-arms the overlay effect group for the ids 0, 1 and 6 through
 * armEffectGroup(0, 1, 6, 0) - a0=0, a1=1 and a2=6 materialised before the jal
 * and a3 zeroed in that call's delay slot - then calls the helper at
 * 0x801C1400 with the constant argument 0, and finally the per-id helper
 * tearEffectById with the constant argument 6. It takes no arguments and returns
 * nothing; the 0x18-byte frame only keeps $ra across the three calls and each
 * later constant is materialised in the delay slot of its own call. The 60
 * bytes mirror the exact siblings armEffectGroupTear (0x801FD38C),
 * armEffectGroupTear2 (0x801FD3C8), armEffectGroup1 (0x801FD460) and
 * armEffectGroup12 (0x801FD49C), which run the same arm call and helper tail
 * with their own id immediates; this span carries the id 6 in both the arm call
 * and the trailing per-id helper. The name is this target's existing map row
 * for the address. The body was transcribed from the armEffectGroupTear
 * statement shape with this span's own immediates.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestSinglePartyMember(void) {
  armEffectGroup(0, 1, 6, 0);
  func_801C1400(0);
  tearEffectById(6);
}
