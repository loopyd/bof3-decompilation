#include "bof3/world/area03213_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F2EE4
 * @behavior slot-4 entry of the local handler pointer table (T_801F3F6C):
 * calls the shared work-area reset helper. Slot semantics beyond the
 * table membership are unproven.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callWorkReset(void) {
  stateClearWorkHead();
}
