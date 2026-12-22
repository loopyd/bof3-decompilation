#include "bof3/ui/game00_internal.h"

/* @behavior advances the front-route workflow after its resource, update, and
 * readiness gates are satisfied.
 * @source 0x80197C1C
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceFrontRouteStage(void) {
  u8   local_ready;
  u16* state;

  local_ready = advanceWorkRecordStages();
  updateWorkRecords();
  runFrameFinalizationServices();
  if (func_80162D00() && local_ready && viewGateState == 0) {
    state = &frontPhaseIndexState;
    (*state)++;
  }
}
