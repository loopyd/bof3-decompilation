#include "bof3/battle/battle15_internal.h"

/* @behavior dispatches the finalize-selection substate byte through the function
 * table rooted at `battle_selection_finalize_substate_table`.
 * @source 0x80097D1C
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable4408(void) {
  finalizeSubstateTable[D_801462E4]();
}
