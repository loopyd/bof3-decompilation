#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F644
 * @behavior Stores 4 into battle state byte battleState and 0x46 into battle
 * state halfword battleStateCode, then calls storeNegatedScaledValue.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreModifier(void) {
  battleState = 4;
  battleStateCode = 0x46;
  storeNegatedScaledValue();
}
