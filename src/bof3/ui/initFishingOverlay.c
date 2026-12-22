#include "bof3/ui/game00_internal.h"
#include "gpu/prim.h"
#include "bof3/core/slus_variables.h"

extern u32 fishingEntryCounterState; /* @source 0x8014503C @kind data */

/* @source 0x801984E8
 * @behavior Increments fishingEntryCounterState, initializes AREA030 fishing
 * column counts, sets front local mode 1, updates the world scene and finishes
 * frame services, submits a RECT through SetDrawMove and appendRenderPrim,
 * updates the AREA030 overlay frame, clears D_80143F22/D_80143BB0 and bit
 * 0x40 of D_8014625A, and advances the front sub-state word.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initFishingOverlay(void) {
  RECT rect;
  u32* counter;

  counter = &fishingEntryCounterState;
  *counter = *counter + 1;
  initializeSelectedColumnCounts();
  setFrontLocalMode(1);
  updateWorldSceneFrame();
  finishFrameServices();
  rect.x = 0;
  rect.w = 0x40;
  rect.h = 0x78;
  rect.y = framePageIndexState * 0xF0 + 0x50;
  SetDrawMove((DR_MOVE*)g_PrimCursor, &rect, 0x340, 0x100);
  appendRenderPrim(5, 24);
  stateOverlayFrameUpdate();
  D_80143F22 = 0;
  D_80143BB0 = 0;
  D_8014625A &= ~0x40;
  frontPhaseIndexState++;
}
