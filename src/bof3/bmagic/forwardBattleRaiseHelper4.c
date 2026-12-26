#include "bof3/bof3.h"

void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 */
void clearQueuedSlotState(void);

/* Shared battle byte at 0x80146384 of the main executable: the zero-extended
 * byte the helper markBattlerTargetReady consumes, the same address-derived
 * cell the exact sibling lifts of this target bind. Its role is not
 * established here, so it keeps its address-derived name; this target's
 * generated undefined-syms map already binds the address. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared battle global halfword at 0x801462E8. The sibling battle lifts bind
 * the same halfword; it lives outside this overlay, so it keeps its
 * address-qualified name. Which battle state bit 0x4 records is not
 * established by this span, so the cell stays offset-anchored. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EF350
 * @behavior Sixth entry, index 5, of the six-entry code pointer run at
 *           0x801EEC04 (0x801EECC0, 0x801EF0F8, 0x801EF234, 0x801EF2A8,
 *           0x801EF31C, 0x801EF350), which dispatchWorkStep copies into its
 *           own 0x30-byte frame and indexes with work-object unsigned byte 1, so
 *           this body runs with no arguments and returns no value. It reads the
 *           shared battle byte at 0x80146384 with an unsigned byte load before
 *           the frame is created because the call argument is its only
 *           consumer, passes the zero-extended value to the shared helper
 *           markBattlerTargetReady, raises bit 0x4 of the shared battle global
 *           halfword at 0x801462E8 (unsigned halfword load, the R3000 load-delay
 *           nop, ori 0x4, then a halfword store that re-materialises its address
 *           into $at instead of keeping one base register live across the call
 *           the way the sibling stateRaiseFlagCall entry at 0x801EF31C does) and
 *           then invokes the shared helper clearQueuedSlotState. The 0x18-byte
 *           frame keeps only $ra at 0x10 across the two calls, every call delay
 *           slot in the span is nop, and nothing is returned. The 72 bytes are
 *           byte-identical to the exact emi/bmagic/magic010/00@0x801EEF58 lift
 *           in src/bof3/bmagic/forwardBattleRaiseHelper.c and the exact
 *           emi/bmagic/magic015/00@0x801EF200 lift in
 *           src/bof3/bmagic/forwardBattleRaiseHelper3.c, so the clone lever
 *           applied; only the map name is target-qualified and this target's
 *           symbols.txt supplies the named bindings. The span sits between the
 *           reviewed boundaries at 0x801EF31C, whose span ends at this address,
 *           and 0x801EF398, so the carve lever did not apply.
 * @status exact
 * @match 100.00
 * @residual none
 */
void forwardBattleRaiseHelper(void) {
  markBattlerTargetReady(D_80146384);
  battleFlagsState |= 4;
  clearQueuedSlotState();
}