#include "bof3/battle/battle15_internal.h"

/* @behavior dispatches the secondary-selection substate byte through the function
 * table rooted at `battle_selection_secondary_substate_table`.
 * @source 0x80098388
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable4450(void) {
  secondarySubstateTable[D_801462E4]();
}
