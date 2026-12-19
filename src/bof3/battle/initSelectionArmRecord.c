#include "bof3/battle/battle15_internal.h"

/* @source 0x80098254
 * @behavior initializes battle selection/action state via setup mode 0x104, selects slot 0, sets active selection flags, resets state, and increments the counter.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initSelectionArmRecord(void) {
  u8 counter;

  queueFrontendCue(0x104);
  battleSelectionGate = 0;
  BATTLE_ACTIVE_SELECTION_SLOT_PTR[1] = 0;
  *(u32*)(BATTLE_ACTIVE_SELECTION_SLOT_PTR + 0xC) |= 1;
  D_801EBF08_PTR->unk_01 = 2;
  counter = selectionStepCounter;
  D_801462E1 = 1;
  battleDispatchStep = 0;
  D_801462E3 = 0;
  selectionStepCounter = counter + 1;
}
