#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D3350
 * @behavior dispatches the selected entry's +0x11 action.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryActionMode02(void) {
  updateEntryActionPanel((u16)(masterActionBaseTable[masterIndex] + 0x11));
}
