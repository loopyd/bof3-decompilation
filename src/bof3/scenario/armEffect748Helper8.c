#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */
void func_801C1630(void);

/* @source 0x801FE014
 * @behavior Overlay handler reached only indirectly: the address is word 24
 * (the word stored at 0x801FE51C) of the 38-entry in-image code-pointer table
 * at 0x801FE4BC that func_801FD280 (0x801FD280) indexes with the signed byte
 * returned by findPendingWorldRecord(0x801FE474, 0x0E) and calls with jalr, so no
 * in-image jal targets this address. It first re-arms the overlay effect group
 * for the ids 7, 4 and 8 through armEffectGroup(7, 4, 8, 0) - a0=7, a1=4, a2=8
 * materialised in that order before the jal and a3 zeroed in that call's delay
 * slot - then calls the helper at 0x801C1400 with the constant argument 0,
 * then the per-id helper tearEffectById with the constant argument 8, and
 * finally func_801C1630 with no arguments. It takes no arguments of its own,
 * reads no memory and writes none; the 0x18-byte frame only keeps $ra across
 * the four calls, each constant is materialised by its own addiu before its
 * jal - the 0 for func_801C1400 in that jal's delay slot - and the
 * func_801C1630 call keeps a nop slot. Its 68 bytes are the same
 * arm-then-three-helpers shape as the gate-exact family siblings in this
 * overlay (0x801FDCF4, 0x801FDD38, 0x801FDDC8, 0x801FDE0C and 0x801FDECC of
 * the same table) and differ from the table entry 21 handler at 0x801FDECC in
 * exactly three bytes, the armEffectGroup second argument (4 here, 6 there),
 * its third argument (8 here, 5 there) and the tearEffectById argument (8 here,
 * 6 there); no byte-identical sibling exists in this repository's lifted
 * sources.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffect748Helper8(void) {
  armEffectGroup(7, 4, 8, 0);
  func_801C1400(0);
  tearEffectById(8);
  func_801C1630();
}
