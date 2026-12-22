#include "bof3/ui/game00_internal.h"

extern u16 battleFlagsState; /* @source 0x801462E8 @kind data */
extern u8 battleModeState; /* @source 0x801462EA @kind data */
extern u8 emiLoaderState; /* @source 0x80146854 @kind data */
extern u8 loaderPrimaryEffectState; /* @source 0x80146855 @kind data */
extern u8 loaderSecondaryEffectState; /* @source 0x80146856 @kind data */
extern u8 routeCopySourceState[]; /* @source 0x80148A50 @kind data */
extern s8 emiAudioChannelTable[]; /* @source 0x80148FC0 @kind data */
extern void initStreamSlot(u32 slot_id); /* @source 0x80161FDC @kind function */
extern void prepareRowPairState(s32 arg0, s32 arg1); /* @source 0x8016B968 @kind function */
extern u8 routeCopyDestState[]; /* @source 0x8018E268 @kind data */
extern u8 battleRouteIndexTable[]; /* @source 0x801CD78F @kind data */
extern u16 frontRouteSlotTable[]; /* @source 0x801CD86C @kind data */

/* @source 0x80197C94
 * @behavior Runs func_801C1400(1), initializePartyWorkRecords,
 * updateWorkRecords and runFrameFinalizationServices; when D_80146325 bit 0x40
 * is clear, stages the selected front row through prepareRowPairState, the
 * 1376-byte route copy and stopSelectionFx unless frontSelection is 0xff, then
 * sets emiLoaderState bit 0x40; clears loader effect bytes, selects stream
 * slot 6/7 from scenarioState.scenario_id (<8) or the battle-mode route tables,
 * calls initStreamSlot and func_80158E50, clears the battle control bytes and
 * advances frontPhaseIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceFrontRouteTransition(void) {
  u16* substate;
  u32 slot;
  u32 i;
  u32 mode;

  func_801C1400(1);
  initializePartyWorkRecords();
  updateWorkRecords();
  runFrameFinalizationServices();
  if ((D_80146325 & 0x40) == 0) {
    if (frontSelection != 0xFF) {
      prepareRowPairState(emiAudioChannelTable[D_80181EBA[frontSelection * 4]],
                          D_80181EBB[frontSelection * 4]);
      for (i = 0; i < 1376; i++) {
        routeCopyDestState[i] = routeCopySourceState[i];
      }
      stopSelectionFx(D_80181EBA[frontSelection * 4], D_80181EBB[frontSelection * 4]);
    }
    emiLoaderState |= 0x40;
  }
  mode = battleModeState;
  loaderSecondaryEffectState = 0;
  loaderPrimaryEffectState = 0;
  if (mode != 0) {
    slot = frontRouteSlotTable[battleRouteIndexTable[mode * 4]];
  } else {
    slot = scenarioState.scenario_id < 8 ? 6 : 7;
  }
  initStreamSlot(slot);
  func_80158E50();
  substate = &frontPhaseIndexState;
  D_80146329 = 0;
  battleFlagsState = 0;
  D_801462E0 = 0;
  D_801462E1 = 0;
  battleDispatchStep = 0;
  D_801462E3 = 0;
  D_801462E4 = 0;
  *substate = *substate + 1;
}
