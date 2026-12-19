#include "bof3/ui/game00_internal.h"

/* @behavior Runs the ordered front-end work-service chain: dispatches the
 * scenario sub-state, updates the shared entry services, advances the
 * work-area records and the shared frame services, publishes the active work
 * record and finishes with the palette record update and the shared
 * post-service hook. Takes no arguments and returns nothing.
 * @source 0x801991B8
 * @status exact
 * @match 100.00
 * @residual none
 */
void runFrontWorkServices(void) {
  callSubstate();
  func_8015A7E8();
  func_80199440();
  updateWorkAreaRecords();
  updateWorldSceneFrame();
  advanceSharedWorkRecords();
  runWorkRecordServices();
  stateActiveGameRecords();
  publishActiveWorkRecord();
  func_80196C8C();
  renderPaletteWorkRecords();
  finishFrameServices();
}
