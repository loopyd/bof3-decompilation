#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FD460
 * @behavior Overlay handler reached only indirectly (no in-image `jal` targets
 * it): it first re-arms the overlay effect group for the ids 0, 1 and 2 through
 * armEffectGroup(0, 1, 2, 0) - a0=0, a1=1 and a2=2 materialised before the jal
 * and a3 zeroed in that call's delay slot - then calls the helper at
 * 0x801C1400 with the constant argument 0, and finally the per-id helper
 * tearEffectById with the constant argument 1. It takes no arguments, returns
 * nothing, reads no memory of its own and writes none; the 0x18-byte frame only
 * keeps $ra across the three calls. The 60 bytes are byte-identical to the
 * exact sibling scena06 armEffectGroup1 (0x801FE15C) and to this target's own
 * armEffectGroup12 (0x801FD49C); a `cmp` of the two payload spans proved the
 * whole 60-byte equality, and `bin/harness lift clone` reported the same
 * byte-identity against armEffectGroup1.c, so the statement order, operand
 * forms and declaration style were copied from that exact sibling. The name is
 * this target's existing map row for the address; the filename carries the
 * Copy suffix because armEffectGroup1.c belongs to the scena06 lift.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffectGroup1(void) {
  armEffectGroup(0, 1, 2, 0);
  func_801C1400(0);
  tearEffectById(1);
}
