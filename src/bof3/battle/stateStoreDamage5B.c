#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F4BC
 * @behavior Stores 4 into battle state byte battleState and 0x5B into battle
 * state halfword battleStateCode, then calls storeIndexedDamageResult.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreDamage5B(void) {
  battleState = 4;
  battleStateCode = 0x5B;
  storeIndexedDamageResult();
}
