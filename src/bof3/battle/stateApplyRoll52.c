#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F4F4
 * @behavior Stores 4 into battle state byte battleState and 0x52 into battle
 * state halfword battleStateCode, then calls querySelectionRollClamp with argument 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateApplyRoll52(void) {
  battleState = 4;
  battleStateCode = 0x52;
  querySelectionRollClamp(1);
}
