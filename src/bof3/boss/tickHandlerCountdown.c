#include "bof3/bof3.h"

/* Shared main-executable readiness helper: it consumes the zero-extended
 * shared battle byte passed here. The sibling overlay lifts
 * forwardBattleRaiseIs and stateCountdownRecordDecrement declare this same
 * address under the same name; this target's regenerated
 * undefined_funcs_auto.txt binds the address for this call site. */
void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 */

/* Shared helper of this overlay family, named by this target's own
 * symbols.txt; the siblings callHelperElseUpdate and callEnemyUpdateRefresh
 * declare the same prototype. */
void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* Shared battle byte at 0x80146384: the zero-extended battle target byte that
 * markBattlerTargetReady consumes. It lives in the main executable, outside
 * this overlay, so it keeps its address-qualified name. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared battle work record pointer in main RAM, published outside this
 * overlay's image. The in-target lift callHelperElseUpdate and the sibling
 * bmagic lifts bind the same cell; every access here is byte-addressed, so
 * the declaration keeps the byte view only. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* @source 0x800C2030
 * @behavior Countdown step of this overlay work state machine: its address
 *           is the word at 0x800C1834, entry 12 of the overlay header
 *           pointer run 0x800C1804 through 0x800C1834, so no jal names it
 *           and the main program calls it directly. It loads the shared
 *           battle byte at 0x80146384 unsigned and passes it to the shared
 *           EXE-side helper markBattlerTargetReady, then re-reads the shared
 *           battle work record pointer at 0x801EB4E0 and decrements that
 *           record's byte 0xA by one at byte width (lbu 0xA / addiu -1 /
 *           sb 0xA), the stored value never tested, with the store
 *           scheduled into the second call's delay slot. It then invokes
 *           the shared helper clearQueuedSlotState with no arguments. The
 *           first call's delay slot is a nop, the 0x18-byte frame keeps
 *           only $ra at 0x10 across the two calls, and the function takes
 *           no arguments, returns nothing and writes no other state. The
 *           roles of battle byte 0x80146384 and record byte 0xA beyond
 *           their use here are not established, so they stay
 *           address- and offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickHandlerCountdown(void) {
  markBattlerTargetReady(D_80146384);
  battleCurrentLocalWork[0xA]--;
  clearQueuedSlotState();
}