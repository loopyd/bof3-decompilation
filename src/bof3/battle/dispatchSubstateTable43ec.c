#include "bof3/battle/battle15_internal.h"

/* @behavior dispatches the confirm-selection substate byte through the function
 * table rooted at `battle_selection_confirm_substate_table`.
 * @source 0x80096F3C
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable43ec(void) {
  confirmSubstateTable[D_801462E4]();
}
