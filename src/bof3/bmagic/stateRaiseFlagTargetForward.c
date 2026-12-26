#include "bof3/bof3.h"

void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 */
void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* Shared battle byte at 0x80146384: the zero-extended battle target byte that
 * markBattlerTargetReady consumes. It lives in the main executable, outside
 * this overlay, so it keeps its address-qualified name; this target's generated
 * undefined_syms_auto.txt already binds the address. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared battle global halfword at 0x801462E8. It lives in the main
 * executable, outside this overlay, so it keeps its address-qualified name.
 * The original materialises the address once (lui/addiu into $v1) before the
 * frame is completed and keeps that one register live, so the read-modify-write
 * is written through a local pointer; a plain global access would
 * re-materialise the address into $at for the store. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EF09C
 * @behavior Entry 4 (index 4) of the five-word work-byte-1 handler run at
 *           0x801EEC04 (0x801EEC98, 0x801EEF08, 0x801EF01C, 0x801EF068 and this
 *           address) that dispatchWorkStep copies into its own frame and
 *           selects with the unsigned byte 1 of the scratchpad work object at
 *           0x1F800044, so no word in this payload and no jal names the body.
 *           It raises bits 0x2004 of the shared battle global halfword at
 *           0x801462E8 with an unsigned halfword read-modify-write whose
 *           address is materialised once and held in one register, loads the
 *           shared battle byte at 0x80146384 unsigned and passes the
 *           zero-extended value to the shared helper markBattlerTargetReady at
 *           0x800A9820 with the halfword store filling that call's delay slot,
 *           and then invokes the shared helper clearQueuedSlotState at
 *           0x801E5988 with no arguments. The 0x18-byte frame only keeps $ra at
 *           0x10 across the two calls. It takes no arguments, returns nothing
 *           and reads or writes no other state. The boundary comes from this
 *           overlay's own Splat segment, whose next row callWorkStepTable
 *           starts at 0x801EF0DC. Representation note: the read-modify-write
 *           statement placed before the markBattlerTargetReady call measured
 *           16/16 instructions and 64->64 bytes because the compiler keeps the
 *           halfword address in one register, computes the OR into $v0 before
 *           the call and sinks the store into the call's delay slot; the same
 *           RMW written after the call measured 10/16 (58.82%) because the
 *           store then sank into clearQueuedSlotState's delay slot, and a
 *           split value/call/store form spilled $v0/$v1 to $s0/$s1 and grew
 *           the frame to 0x20 (31.58%).
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRaiseFlagInvoke(void) {
  u16 *flags = (u16 *)&battleFlagsState;

  *flags |= 0x2004;
  markBattlerTargetReady(D_80146384);
  clearQueuedSlotState();
}
