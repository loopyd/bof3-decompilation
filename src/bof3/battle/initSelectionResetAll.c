#include "bof3/battle/battle15_internal.h"

/* @source 0x80096E14
 * @behavior Calls 0x8015DF18(0x104), clears byte 0x801462EF, stores 1 at byte +0x01
 * through the pointer at 0x801EB4D8 and 2 at byte +0x01 through the pointer at
 * 0x801EBF08, sets byte 0x801462E1 to 1, clears bytes 0x801462E2 through
 * 0x801462E4, and increments byte 0x80146303 modulo 256.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initSelectionResetAll(void) {
  u8 counter;

  queueFrontendCue(0x104);
  battleSelectionGate = 0;
  BATTLE_ACTIVE_SELECTION_SLOT_PTR[1] = 1;
  D_801EBF08_PTR->unk_01 = 2;
  counter = selectionStepCounter;
  D_801462E1 = 1;
  battleDispatchStep = 0;
  D_801462E3 = 0;
  D_801462E4 = 0;
  selectionStepCounter = counter + 1;
}
