#include "bof3/battle/battle15_internal.h"

/*
 * @source 0x800A581C
 * @behavior Calls queueFrontendCue(0x104), sets menuArmModeState to 2, sets bit 2 in local work field unk_128, and increments D_801462E4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupMode104ArmWork(void) {
  u8* counter;

  queueFrontendCue(0x104);
  menuArmModeState = 2;
  D_801EBF08_PTR->unk_128 |= 4;
  counter = &D_801462E4;
  *counter = *counter + 1;
}
