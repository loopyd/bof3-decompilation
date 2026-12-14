#include "bof3/battle/battle15_internal.h"


/* @source 0x800B2104
 * @behavior Dispatches the handler selected by the panel task's state byte
 * from the table at 0x800B6E20, then forwards the panel task to
 * func_800B25C0.
 * @status exact
 * @match 100.00
 * @residual none
 */

void callPanelStateTable64(void) {
  battlePanelStateHandler[battlePanelRoot->state]();
  func_800B25C0(battlePanelRoot);
}
