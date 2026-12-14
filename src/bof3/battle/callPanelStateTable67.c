#include "bof3/battle/battle15_internal.h"


/* @source 0x800B2478
 * @behavior Dispatches the handler selected by the panel task state byte +0x03
 * from the table at 0x800B6E50, then forwards the panel task to func_800B3AE8.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callPanelStateTable67(void) {
  battlePanelStateHandler3[battlePanelRoot->state]();
  func_800B3AE8(battlePanelRoot);
}
