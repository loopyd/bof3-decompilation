#include "bof3/battle/battle15_internal.h"

/* @source 0x8009FAE4
 * @behavior Raises bit 0x4000 of the battle global halfword localReadyFlags, copies
 *   the battle bytes actingBattlerWorkIndex and battleTargetCode into battlerWorkIndexCopy and battleTargetCodeCopy,
 *   then runs the selection-input refresh pass stateRefreshFlagStatus.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlagCopy4000(void) {
  volatile u16 *flags = &localReadyFlags;
  u16 value;
  u8 first, second;

  value = *flags;
  first = actingBattlerWorkIndex;
  second = battleTargetCode;
  *flags = value | 0x4000;
  battlerWorkIndexCopy = first;
  battleTargetCodeCopy = second;
  stateRefreshFlagStatus();
}
