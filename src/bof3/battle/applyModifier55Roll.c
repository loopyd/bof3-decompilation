#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F3DC
 * @behavior Stores 4 into battle state byte battleState and 0x55 into battle
 * state halfword battleStateCode, then calls querySelectionRollClamp with argument 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyModifier55Roll(void) {
  battleState = 4;
  battleStateCode = 0x55;
  querySelectionRollClamp(0);
}
