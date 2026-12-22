#include "bof3/ui/game00_internal.h"

/* @behavior waits for the active frontend operation and EMI loader, clears the
 * next-operation state, records its reset result, and advances.
 * @source 0x80197E54
 * @status exact
 * @match 100.00
 * @residual none
 */
void completeFrontRouteOperation(void) {
  u8   local_ready;
  u16* state;

  local_ready = checkWorkRecordReadiness();
  updateWorkRecords();
  runFrameFinalizationServices();
  if (func_80162D00() && local_ready) {
    viewScaleState = 0;
    D_80146329 = 0;
    D_801462E0 = 0;
    D_801462E1 = 0;
    battleDispatchStep = 0;
    D_801462E3 = 0;
    D_801462E4 = 0;
    localBattlerCount = findModeFreeSlot(1);
    state = &frontPhaseIndexState;
    (*state)++;
  }
}
