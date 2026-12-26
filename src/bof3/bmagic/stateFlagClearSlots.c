#include "bof3/bof3.h"

/* Shared battle buffer-copy helper at 0x800AFC54, outside this overlay's image
 * and owned by the battle targets (raw entry, emi/battle/battle/15@0x800AFC54).
 * This lift only calls it and sets no argument register, so the prototype
 * follows the call site and returns nothing. This is the first function in this
 * overlay to reach the helper, so the target's own symbols.txt carries the row
 * copyBattleBuffer = 0x800AFC54, which the sibling bmagic lifts (magic056/03,
 * magic015/00) bind the same way; the generated undefined_funcs_auto.txt then
 * resolves the address for the asm spans. */
void copyBattleBuffer(void); /* @source 0x800AFC54 @kind data */

/* Shared queued-slot state clear helper at 0x801E5988. This target's own
 * symbols.txt binds the address (clearQueuedSlotState = 0x801E5988), and the
 * sibling lifts declare the prototype locally as the exact siblings
 * stateRaiseFlagCall and forwardBattleRaiseIs do. */
void clearQueuedSlotState(void);

/* Shared battle global halfword at 0x801462E8. It lives in the main
 * executable, outside this overlay, so it keeps the sibling battle lifts'
 * evidenced name. This is the first function in this overlay to reach the cell,
 * so the target's own symbols.txt carries the row battleFlagsState =
 * 0x801462E8, which the sibling bmagic lifts bind the same way; the generated
 * undefined-syms map then resolves the address for the asm spans. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EEFD8
 * @behavior Work byte 1 state 2 of this overlay: entry 2 of the three-word
 *           handler table at 0x801EEC04 (0x801EEC98, 0x801EEF68, 0x801EEFD8),
 *           which the dispatcher at 0x801EEC38 copies into its frame and
 *           indexes with the scratchpad work object's byte 1, so the body runs
 *           while work byte 1 is 2. It invokes the shared battle buffer-copy
 *           helper at 0x800AFC54 with no arguments, then raises bit 0x4 of the
 *           shared battle global halfword at 0x801462E8 with an unsigned
 *           halfword read-modify-write whose address is materialized once
 *           because both the load and the store use it, and finally invokes
 *           the shared helper clearQueuedSlotState at 0x801E5988 with no
 *           arguments; the halfword store fills that call's delay slot. The
 *           0x18-byte frame only keeps $ra at 0x10 across the two calls. It
 *           takes no arguments, returns nothing and reads or writes no other
 *           state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlagClearSlots(
    void) {
  u16 *flags = (u16 *)&battleFlagsState;

  copyBattleBuffer();
  *flags |= 4;
  clearQueuedSlotState();
}