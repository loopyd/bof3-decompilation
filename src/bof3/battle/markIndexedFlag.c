#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F6B4
 * @behavior Stores 4 into battle state byte D_80146375 and 0x56 into battle
 * state halfword battleStateCode, then calls setSelectedBattlerFlag.
 * @status exact
 * @match 100.00
 * @residual none
 */
void markIndexedFlag(void) {
  D_80146375 = 4;
  battleStateCode = 0x56;
  setSelectedBattlerFlag();
}
