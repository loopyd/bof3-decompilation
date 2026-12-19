#include "bof3/ui/game00_internal.h"

/* @behavior initializes the second frontend callback bank, ticks its shared
 * update paths, and advances to the next sub-state.
 * @source 0x80197A60
 * @status exact
 * @match 100.00
 * @residual none
 */
void bank2Init(void) {
  u16* state;

  initializeWorkRouteSteps();
  updateWorkAreaRecords();
  runFrameFinalizationServices();
  state = &D_80143B92;
  (*state)++;
}
