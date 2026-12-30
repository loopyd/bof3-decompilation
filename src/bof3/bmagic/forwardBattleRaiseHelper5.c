#include "bof3/emi/forwardBattleRaiseHelper.h"

void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 @kind function */
void clearQueuedSlotState(void); /* @source 0x801E5988 @kind function */

/* Shared battle byte at 0x80146384: the zero-extended battle target byte that
 * markBattlerTargetReady consumes and that the sibling decrementCountersSubmitStep
 * lift forwards to completeBattlerTarget. It lives in the main executable, outside
 * this overlay, so this target binds the address in its own symbols.txt exactly
 * like the emi/bmagic/magic010/00 and emi/bmagic/magic015/00 lifts do. */
extern u8 battleTargetCode; /* @source 0x80146384 @kind unknown */

/* @source 0x801EEFB8
 * @behavior Reads the shared battle byte at 0x80146384 with an unsigned byte
 * load, passes the zero-extended value to the shared helper
 * markBattlerTargetReady, raises bit 0x4 of the shared battle global halfword
 * at 0x801462E8 (unsigned halfword load, ori, halfword store that
 * re-materialises the address into $at) and then invokes the shared helper
 * clearQueuedSlotState. It takes no arguments, returns nothing and writes no
 * other state; the 0x18-byte frame only keeps $ra across the two calls. The
 * byte load is materialised before the frame is created because the call
 * argument is its only consumer.
 *
 *           In this overlay it is index 3 of the four-entry work-handler run
 *           at 0x801EEC04 (0x801EEC90, 0x801EED2C, 0x801EEE40, 0x801EEFB8),
 *           which dispatchWorkStep copies into the 0x10($sp) record of its
 *           0x28-byte frame and calls on the unsigned work byte 1 selector;
 *           the alternate run at 0x801EEC14 does not include it. Its 72 bytes
 *           are byte-identical to the exact emi/bmagic/magic010/00@0x801EEF58
 *           lift in src/bof3/bmagic/forwardBattleRaiseHelper.c; the clone
 *           adapter confirmed byte identity and the source path is owned per
 *           target, so this body was transcribed onto this target's own
 *           symbol bindings.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_FORWARD_BATTLE_RAISE_HELPER(forwardBattleRaiseHelper, battleTargetCode);