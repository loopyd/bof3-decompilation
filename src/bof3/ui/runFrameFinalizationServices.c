#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801992B8
 * @behavior Runs the ordered frame-finalization service sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runFrameFinalizationServices(void) {
  updateWorldSceneFrame();
  advanceSharedWorkRecords();
  runWorkRecordServices();
  stateActiveGameRecords();
  publishActiveWorkRecord();
  renderPaletteWorkRecords();
  finishFrameServices();
}
