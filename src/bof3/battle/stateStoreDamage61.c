#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F60C
 * @behavior Stores 4 into battle state byte battleState and 0x61 into battle
 * state halfword battleStateCode, then calls storeIndexedDamageResult.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreDamage61(void) {
  battleState = 4;
  battleStateCode = 0x61;
  storeIndexedDamageResult();
}
