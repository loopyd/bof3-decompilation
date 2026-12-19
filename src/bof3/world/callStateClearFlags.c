#include "bof3/world/area03004_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

extern u8 padIndexGate; /* @source 0x80144288 @kind unknown */
extern void (*stateDispatchHandlers[])(void); /* @source 0x801E1FBC @kind data */

/* @source 0x801D56F4
 * @behavior Clears the work-record header through stateClearWorkHead when the
 * shared gate byte at 0x80144288 is nonzero or byte 0x80144281 is not 14.
 * Otherwise dispatches work-record byte 2 through the table at 0x801E1FBC.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callStateClearFlags(void) {
  if (padIndexGate != 0 || panelPhaseState != 14) {
    stateClearWorkHead();
  } else {
    stateDispatchHandlers[SPAD_PTR_SLOT(u8, 0x44)[2]]();
  }
}
