#include "bof3/battle/battle03_internal.h"

/* @behavior copies the four-entry handler table and dispatches the entry
 * selected by the current panel-task byte-3 state.
 * @source 0x801EA7DC
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchPanelTaskState(void) {
  Battle03FourDispatchTable table;

  table = panelRingStateHandlers;
  table.handlers[((u8*)battlePanelRoot)[3]]();
}
