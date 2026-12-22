#include "bof3/ui/game00_internal.h"

/* @behavior runs the front-route workflow's paired local updates, ticks the
 * shared paths, and advances to its final sub-state.
 * @source 0x80197EFC
 * @status exact
 * @match 100.00
 * @residual none
 */
void finalizeFrontRouteUpdates(void) {
  u16* state;

  updateSelectedWorkPosition();
  advanceWorkRecordsSequence();
  updateWorkRecords();
  runFrameFinalizationServices();
  state = &frontPhaseIndexState;
  (*state)++;
}
