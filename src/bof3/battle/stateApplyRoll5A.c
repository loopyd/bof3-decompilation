#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F52C
 * @behavior Stores 4 into battle state byte battleState and 0x5A into battle
 * state halfword battleStateCode, then calls querySelectionRollClamp with argument 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateApplyRoll5A(void) {
  battleState = 4;
  battleStateCode = 0x5A;
  querySelectionRollClamp(1);
}
