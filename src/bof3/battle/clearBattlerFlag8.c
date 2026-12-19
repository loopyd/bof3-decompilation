#include "bof3/battle/battle15_internal.h"

/* @source 0x8009DFEC
 * @behavior Applies the 0x8 flags value to the active battler index byte
 *   damageTargetIndexState through stateClearStatusBits, then runs the selection-input pass
 *   stateRefreshFlagStatus.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearBattlerFlag8(void) {
  stateClearStatusBits(damageTargetIndexState, 8);
  stateRefreshFlagStatus();
}
