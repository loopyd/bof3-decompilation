#include "bof3/battle/battle15_internal.h"

/* @source 0x8009FFB4
 * @behavior Applies the 0xBFC flags value to the active battler index byte
 *   damageTargetIndexState through stateClearStatusBits, then negates the selection halfword
 *   selected by that same index through storeNegatedSelection.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearStatusBFC(void) {
  stateClearStatusBits(damageTargetIndexState, 0xBFC);
  storeNegatedSelection();
}
