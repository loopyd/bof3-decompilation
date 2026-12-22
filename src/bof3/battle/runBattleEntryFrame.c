#include "bof3/battle/battle03_internal.h"

extern u8 uiWorkHeadState; /* @source 0x80148330 @kind data */
extern void dispatchBattleModeHandler(void); /* @source 0x801D112C @kind function */
extern void runDispatchSlotHandlers(void); /* @source 0x801DE43C @kind function */
extern void updateWorldSceneFrame(void); /* @source 0x801527E4 @kind function */
extern void publishOccupiedEnemyWork(void); /* @source 0x801E2284 @kind function */
extern void stateActiveGameRecords(void); /* @source 0x801A0514 @kind function */
extern void callActiveGameKind(void); /* @source 0x801A061C @kind function */
extern void advanceSharedWorkRecords(void); /* @source 0x8015A758 @kind function */
extern void publishActiveWorkRecord(void); /* @source 0x8019A0E4 @kind function */
extern void advanceActivePaletteSlots(void); /* @source 0x80196C8C @kind function */
extern void renderPaletteWorkRecords(void); /* @source 0x8019625C @kind function */
extern void runUiWorkHandlers(void); /* @source 0x80158C80 @kind function */
extern void finishFrameServices(void); /* @source 0x8014BA54 @kind function */

/* @source 0x801D1014
 * @behavior Early battle entry frame: checks the shared halfword mask 0x0002,
 * uiWorkHeadState, D_801462E0 and the shared byte mask 0x02 before dispatching
 * the battle mode handler; runs the local/enemy work setup sequence;
 * conditionally calls the active record or active kind handler on
 * enemyHandlerMode; then advances shared work, publishes the active record,
 * calls advanceActivePaletteSlots (0x801D10FC) before renderPaletteWorkRecords
 * (0x801D1104), then calls runUiWorkHandlers, and finishes frame services. No
 * arguments; void return.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runBattleEntryFrame(void) {
  if ((BATTLE_GLOBAL_HALF_62E8 & 0x0002) == 0) {
    if (uiWorkHeadState == 0 || D_801462E0 == 5) {
      if ((D_80146329 & 0x02) == 0 || D_801462E0 == 5) {
        dispatchBattleModeHandler();
      }
    }
  }

  setupAllLocalWork();
  dispatchEnemyModeHandlers();
  runDispatchSlotHandlers();
  updateWorldSceneFrame();
  runQueuedSlotHandlers();
  runActiveLocalHandlers();
  publishOccupiedEnemyWork();
  if (enemyHandlerMode != 0) {
    stateActiveGameRecords();
  } else {
    callActiveGameKind();
  }
  advanceSharedWorkRecords();
  publishActiveWorkRecord();
  advanceActivePaletteSlots();
  renderPaletteWorkRecords();
  runUiWorkHandlers();
  finishFrameServices();
}
