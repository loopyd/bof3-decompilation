#include "bof3/world/area02613_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F2D3C
 * @behavior mode-3 handler of the entry mode dispatch table (workStepHandlers):
 * calls the shared work-area reset helper.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callWorkReset2(void) {
  stateClearWorkHead();
}
