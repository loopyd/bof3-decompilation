#include "bof3/ui/game01_internal.h"

/* @behavior while the EXE gate is active, updates the frontend prompt;
 * otherwise clears the prompt selection and returns the overlay to state zero.
 * @source 0x801D0FB8
 * @status exact
 * @match 100.00
 * @residual none
 */
void updatePrompt(void) {
  if (gameCallbackSlotTable == 0u) {
    D_80145024 = 0xffu;
    GAME_FRONT_STATE = 0u;
  } else {
    drawPrompt();
  }
}
