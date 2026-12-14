#include "bof3/battle/battle15_internal.h"


/* @source 0x800B2258
 * @behavior Dispatches the handler selected by the panel task's state byte
 * from the table at 0x800B6E34, then forwards the panel task to
 * func_800B2C90.
 * @status exact
 * @match 100.00
 * @residual none
 */

void callPanelStateTable65(void) {
  battlePanelStateHandler2[battlePanelRoot->state]();
  func_800B2C90(battlePanelRoot);
}
