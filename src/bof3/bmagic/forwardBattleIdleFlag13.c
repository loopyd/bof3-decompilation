#include "bof3/bof3.h"

void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 */
void clearQueuedSlotState(void);

/* Shared battle byte at 0x80146384: the zero-extended battle target byte that
 * markBattlerTargetReady consumes. It lives outside this overlay, so it keeps its
 * address-qualified name. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared battle global halfword at 0x801462E8. The sibling battle lifts bind the
 * same word (BATTLE_GLOBAL_HALF_62E8); it lives outside this overlay, so it
 * keeps its address-qualified name. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EEE80
 * @behavior Reads the scratchpad work-object pointer cell at 0x1F800044 once
 *           and returns immediately when the work object's byte at offset 0xB
 *           is non-zero. Otherwise it loads the shared battle byte at
 *           0x80146384 unsigned and passes it to the shared helper
 *           markBattlerTargetReady, raises bit 0x4 of the shared battle global halfword
 *           at 0x801462E8 (unsigned halfword load, ori, halfword store) and
 *           then invokes the shared helper clearQueuedSlotState. It takes no
 *           arguments, returns nothing and writes no other state; the
 *           0x18-byte frame only keeps $ra across the two calls. The pointer
 *           cell is loaded before that frame is created, and the halfword
 *           store re-materialises its address into $at instead of keeping one
 *           base register live across the call, which is why the
 *           raise-and-invoke part is written as a plain global access like the
 *           sibling forwardBattleByteThenRaiseFlag4AndInvokeHelper
 *           BmagicMagic01000_801EEF58 rather than through a local pointer. The
 *           96 bytes are byte-identical to the still-unlifted copy at
 *           emi/bmagic/magic222/03@0x801EEE80, so this source was seeded from
 *           the original bytes instead of cloned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void forwardBattleIdleFlag(void) {
  u8 *work = SPAD_PTR_SLOT(u8, 0x44u);

  if (work[0xB] == 0) {
    markBattlerTargetReady(D_80146384);
    battleFlagsState |= 4;
    clearQueuedSlotState();
  }
}
