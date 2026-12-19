#include "bof3/ui/shop00_internal.h"

/* @source 0x801E27BC
 * @behavior handler-table dispatcher: calls panelTaskStripTable[panelTaskRoot->unk_00[2]],
 *           indexing the handler table with panel task byte 2 (framed jalr,
 *           no sibling call).
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchPanelTaskHandler(void) {
  panelTaskStripTable[panelTaskRoot->unk_00[2]]();
}
