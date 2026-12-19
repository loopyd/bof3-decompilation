#include "bof3/battle/battle15_internal.h"

/* @behavior initializes two adjacent battle-state fields through selectionRecordPointerState.record.
 * @source 0x8009E224
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRecordFlag8Field62(void) {
  *((volatile u8*)selectionRecordPointerState.record + 8) = 2;
  (*(s16*)((u32)selectionRecordPointerState.record + 6)) = -0x64;
}
