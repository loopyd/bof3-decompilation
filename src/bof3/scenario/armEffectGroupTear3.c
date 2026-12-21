#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FE210
 * @behavior Overlay handler reached only indirectly: no in-image `jal` targets
 * the address, whose word is stored at 0x801FE4B0 - 0-based word 9 of the
 * in-image code-pointer run at 0x801FE48C (0x801FDFFC ... 0x801FE38C, 18
 * non-null words terminated by the null word at 0x801FE4D4) - so the overlay
 * selects and calls it through a pointer. It first re-arms the overlay effect
 * group for ids 0, 1 and 2 through armEffectGroup(0, 1, 2, 0) - a0=0, a1=1 and
 * a2=2 materialised before the jal and a3 zeroed by `addu $a3,$zero,$zero` in
 * that call's delay slot - then calls the helper at 0x801C1400 with the
 * constant argument 0 (a0 zeroed in its delay slot) and the per-id helper
 * tearEffectById twice, with the constant arguments 1 and 2, each materialised
 * in the delay slot of its own jal, and then returns without the func_801C1630
 * call the adjacent arm-then-three-helpers handlers end with. It takes no
 * arguments of its own, returns nothing, reads no memory and writes none; the
 * 0x18-byte frame only keeps $ra across the four calls. Its first 44 bytes are
 * byte-identical to the exact sibling
 * armEffectGroup1 (0x801FE15C),
 * which runs the same arm call and the same two helper calls and then returns;
 * the address anchor keeps the name target-qualified.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffectGroupTear(void) {
  armEffectGroup(0, 1, 2, 0);
  func_801C1400(0);
  tearEffectById(1);
  tearEffectById(2);
}
