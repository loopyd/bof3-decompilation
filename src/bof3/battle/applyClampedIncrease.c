#include "bof3/battle/battle15_internal.h"

/* @source 0x800A0A04
 * @behavior Runs the selection-input refresh pass stateRefreshFlagStatus, adds 10 to the
 *   clamped byte +0x14 of the record at index 4 of the active selection record
 *   pointer, then forwards the active battler index byte damageTargetIndexState to
 *   func_800A9BD8.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyClampedIncrease(void) {
  stateRefreshFlagStatus();
  clampBattleModifier(0xA, 4);
  func_800A9BD8(damageTargetIndexState);
}
