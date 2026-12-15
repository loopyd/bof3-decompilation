#include "bof3/battle/battle15_internal.h"

/* @source 0x800A2560
 * @behavior Stores 4 into battle state byte battleState and 0x4E into battle
 * state halfword battleStateCode, then calls func_8009E500.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateEnterAction4E(void) {
  battleState = 4;
  battleStateCode = 0x4E;
  func_8009E500();
}
