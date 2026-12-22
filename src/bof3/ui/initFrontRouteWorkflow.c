#include "bof3/ui/game00_internal.h"

/* @behavior initializes the front-route workflow, ticks its shared update
 * paths, and advances to the next sub-state.
 * @source 0x80197A60
 * @status exact
 * @match 100.00
 * @residual none
 */
void initFrontRouteWorkflow(void) {
  u16* state;

  initializeWorkRouteSteps();
  updateWorkRecords();
  runFrameFinalizationServices();
  state = &frontPhaseIndexState;
  (*state)++;
}
