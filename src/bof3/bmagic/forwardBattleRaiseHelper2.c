#include "bof3/emi/forwardBattleRaiseHelper.h"

/* Shared battle byte at 0x80146384: the zero-extended battle target byte that
 * markBattlerTargetReady consumes. It lives in the main executable, outside this
 * overlay, so this target binds the address in its own symbols.txt exactly like
 * the emi/bmagic/magic010/00 and emi/battle/battle/03 lifts do. */
extern u8 battleTargetCode; /* @source 0x80146384 @kind unknown */

/* @source 0x801EF010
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
 *           The 72 bytes are byte-identical to the exact emi/bmagic/magic010/00
 *           lift in src/bof3/bmagic/forwardBattleRaiseHelper.c and to seven
 *           further overlay copies; a payload compare measured the span equal
 *           across all 72 bytes, and the clone adapter confirmed byte identity
 *           but the source path is owned per target, so this body was
 *           transcribed onto this target's own symbol bindings.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_FORWARD_BATTLE_RAISE_HELPER(forwardBattleRaiseHelper, battleTargetCode);