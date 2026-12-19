#include "bof3/battle/battle15_internal.h"

/* @source 0x8009FE98
 * @behavior Stores -240 in the halfword at byte +0x04 through the pointer loaded
 * from 0x801463A0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSetMinus240(void) {
  s16* ptr;

  ptr = selectionRecordPointerState.record;
  *(ptr + 2) = -240;
}
