#include "bof3/ui/game00_internal.h"
#include "game/workarea.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x8019EAD4
 * @behavior calls the shared work-area reset helper.
 * @status exact
 * @match 100.00
 * @residual none
 */
WORKAREA_RESET(callWorkReset2)
