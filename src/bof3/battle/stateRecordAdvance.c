#include "bof3/battle/battle03_internal.h"

/* @source 0x801E7528
 * @behavior writes mode two to the current global record and increments work byte one.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRecordAdvance(void) {
  battleCurrentLocalWork->unk_48 = 2;
  SPAD_PTR_SLOT(u8, 0x44u)[1]++;
}
