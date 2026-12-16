#include "bof3/ui/game00_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @behavior zeroes the u16 at D_8014932C, then clears work area flags 0x00-0x04.
 * @source 0x8019DF8C
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetWorkShadow(void) {
  D_8014932C = 0;
  stateClearWorkHead();
}
