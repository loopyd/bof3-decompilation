#include "bof3/battle/battle15_internal.h"

/* @source 0x8009FF7C
 * @behavior Stores 4 into battle state byte battleState and 0x63 into battle
 * state halfword battleStateCode, then calls storeIndexedDamageResult.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreDamage63(void) {
  battleState = 4;
  battleStateCode = 0x63;
  storeIndexedDamageResult();
}
