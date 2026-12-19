#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801DDFD4
 * @behavior Copies the current state byte to its saved slot, then updates the
 * state according to the masked controller input.
 * @status exact
 * @match 100.00
 * @residual none
 */
void saveUpdateTextAdvance(void)
{
  savedTextAdvanceState = textAdvanceState;
  if ((GAME_FRONT_PAD_STATE & 0xE040) != 0) {
    textAdvanceState = 1;
  } else {
    textAdvanceState = 0;
  }
}
