#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F644
 * @behavior Stores 4 into battle state byte D_80146375 and 0x46 into battle
 * state halfword battleStateCode, then calls storeNegatedScaledValue.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreModifier(void) {
  D_80146375 = 4;
  battleStateCode = 0x46;
  storeNegatedScaledValue();
}
