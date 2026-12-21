#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */
void func_801C1630(void);

/* @source 0x801FDDC8
 * @behavior Overlay handler reached only indirectly: the address is word 17
 * (the word stored at 0x801FE500) of the 38-entry in-image code-pointer run at
 * 0x801FE4BC that func_801FD280 (0x801FD280) indexes with the signed byte
 * returned by findPendingWorldRecord(0x801FE474, 0x0E) and calls with jalr, so no
 * in-image jal targets this address. It first re-arms the overlay effect group
 * for the ids 7, 8 and 5 through armEffectGroup(7, 8, 5, 0) - a0=7, a1=8, a2=5
 * and a3 zeroed in that call's delay slot - then calls the helper at 0x801C1400
 * with the constant argument 0, then the per-id helper tearEffectById with the
 * constant argument 5, and finally func_801C1630 with no arguments. It takes no
 * arguments of its own, reads no memory and writes none; the 0x18-byte frame
 * only keeps $ra across the four calls, each constant is materialised by its own
 * addiu before its jal and the func_801C1630 call keeps a nop slot. The 68 bytes
 * are byte-identical to the gate-exact sibling
 * armEffectGroupThenInvokeThreeHelpersScenarioScena1100_801FAC04 (0x801FAC04 of
 * emi/scenario/scena11/00, compared directly in both shipped payloads), and they
 * differ from func_801FDE0C (0x801FDE0C, index 18 of the same table) in exactly
 * one byte, the immediate of the tearEffectById argument (5 here, 8 there).
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffect785Helper5(void) {
  armEffectGroup(7, 8, 5, 0);
  func_801C1400(0);
  tearEffectById(5);
  func_801C1630();
}
