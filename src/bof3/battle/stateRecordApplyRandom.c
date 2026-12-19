#include "bof3/battle/battle15_internal.h"

extern int rand(void);

/* @source 0x8009DF70
 * @behavior Stores -5 into the signed halfword at byte offset 4 of the
 *   selection record pointer selectionRecordPointerState.record, then, when the random value masked to
 *   seven bits is below 0x27, applies the 0x68 flags value to the active
 *   battler index byte damageTargetIndexState through stateClearStatusBits.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRecordApplyRandom(void) {
  ((s16*)selectionRecordPointerState.record)[2] = -5;
  if ((rand() & 0x7F) < 0x27) {
    stateClearStatusBits(damageTargetIndexState, 0x68);
  }
}
