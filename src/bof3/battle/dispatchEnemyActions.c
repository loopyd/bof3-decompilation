#include "bof3/battle/battle03_internal.h"

/* @source 0x801E3BD0
 * @behavior dispatches through enemyActionHandlers using byte three of the object addressed
 * by the non-volatile scratchpad pointer cell battleWork.
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchEnemyActions(void) {
  enemyActionHandlers[((Battle03LocalWork*)battleWork)->unk_03]();
}
