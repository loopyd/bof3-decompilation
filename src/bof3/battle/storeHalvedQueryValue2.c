#include "bof3/battle/battle15_internal.h"

/* @source 0x800A0E68
 * @behavior UNKNOWN: exact behavior is not yet documented.
 * @status exact
 * @match 100.00
 * @residual none
 */

void storeHalvedQueryValue2(void) {

  s32 half;

  half = resolveBattlerDamageAmount(actingBattlerWorkIndex, damageTargetIndexState, 0xFFFF) / 2;
  ((u16*)selectionRecordPointerState.record)[2] = half;
  if (half != 0) {
    querySelectionApplyInput(0x20);
  }
}
