#include "bof3/bof3.h"

void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 */
void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* Shared battle byte at 0x80146384: the zero-extended battle target byte that
 * markBattlerTargetReady consumes. It lives in the main executable, outside this
 * overlay, so this target binds the address in its own symbols.txt exactly like
 * the emi/bmagic/magic010/00 and emi/bmagic/magic008/00 lifts do. */
extern u8 battleTargetCode; /* @source 0x80146384 @kind unknown */

/* Shared battle global halfword at 0x801462E8. The sibling battle lifts bind the
 * same word; it lives outside this overlay, so it keeps its named binding. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EF200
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
 *           In this overlay it is shared as a work-handler entry of two
 *           dispatch tables: index 1 of the four-entry run at 0x801EEC04
 *           (0x801EED0C, 0x801EF150, 0x801EF1CC, 0x801EF200), which
 *           dispatchWorkStep selects on unsigned work byte 1, and index 2 of
 *           the four-entry run at 0x801EEC14 (0x801EF2B4, 0x801EF594,
 *           0x801EF610, 0x801EF200), which dispatchAlternateWorkStep selects
 *           on unsigned work byte 1. Its 72 bytes are byte-identical to the
 *           exact emi/bmagic/magic010/00@0x801EEF58 lift in
 *           src/bof3/bmagic/forwardBattleRaiseHelper.c; the clone adapter
 *           confirmed byte identity and the source path is owned per target,
 *           so this body was transcribed onto this target's own symbol
 *           bindings.
 * @status exact
 * @match 100.00
 * @residual none
 */
void forwardBattleRaiseHelper(void) {
  markBattlerTargetReady(battleTargetCode);
  battleFlagsState |= 4;
  clearQueuedSlotState();
}