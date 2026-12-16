#include "bof3/bof3.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F74F8
 * @behavior Thin scenario wrapper: calls the shared work-area reset helper at
 * 0x80196070 and returns; it is an entry of the overlay-local handler table.
 * The 0x18-byte frame only keeps $ra across the call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callWorkReset(void) {
  stateClearWorkHead();
}