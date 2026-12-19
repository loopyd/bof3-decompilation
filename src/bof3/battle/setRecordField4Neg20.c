#include "bof3/battle/battle15_internal.h"

/* @stores 0x-14 to offset 2 of the pointer loaded from selectionRecordPointerState.record.
 * @behavior stores signed halfword -20 at byte offset 4 through selectionRecordPointerState.record
 * @source 0x8009DE50
 * @status exact
 * @match 100.00
 * @residual none
 */
void setRecordField4Neg20(void) {
  ((s16*)selectionRecordPointerState.record)[2] = -20;
}
