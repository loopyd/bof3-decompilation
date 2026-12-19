#include "bof3/bof3.h"

extern void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 @kind function */
extern void clearQueuedSlotState(void); /* @source 0x801E5988 @kind function */

extern u8 D_80146384; /* @source 0x80146384 @kind unknown */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EEE60
 * @behavior Reads the scratchpad work pointer at 0x1F800044 once. When work
 *           byte 0xB is zero, forwards the unsigned battle byte at 0x80146384
 *           to markBattlerTargetReady, sets mask 0x4 in the shared battle halfword at
 *           0x801462E8, and calls clearQueuedSlotState. Otherwise does nothing.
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
