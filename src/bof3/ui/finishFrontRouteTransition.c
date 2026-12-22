#include "bof3/ui/game00_internal.h"

extern u8 battleStateMaskState; /* @source 0x80146328 @kind data */
extern u8 battleModeState; /* @source 0x801462EA @kind data */
extern u8 routeCopySourceState[]; /* @source 0x80148A50 @kind data */
extern u8 routeCopyDestState[]; /* @source 0x8018E268 @kind data */
extern s8 emiAudioChannelTable[]; /* @source 0x80148FC0 @kind data */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */
extern s32 applyViewHeightState(s16 arg0); /* @source 0x80154FD8 @kind function */
extern void applySelectionRowParams(u32 arg0, u32 arg1, s32 arg2, s32 arg3); /* @source 0x8015D438 @kind function */
extern void requestAudioGainIncrease(u32 arg0, u32 arg1, s32 arg2, s32 arg3); /* @source 0x8015D49C @kind function */
extern void setGuardedRowFlags(s32 arg0, s32 arg1); /* @source 0x8016BB6C @kind function */

/* @source 0x80197F48
 * @behavior Checks readiness per invocation (viewGateState == 0 and
 * isEmiLoaderReady), then records orderTableIndexState=6, runs func_801C1400(0) and
 * resetPartyWorkRecords, clears D_80143F22, applies view height state when
 * D_80146325 mask 0x02 is clear, then unless D_80146325 mask 0x40,
 * battleStateMaskState mask 0x08 or frontSelection==0xff blocks it, copies
 * 1376 bytes from routeCopyDestState back to routeCopySourceState before the three selection-row calls
 * (setGuardedRowFlags, applySelectionRowParams, requestAudioGainIncrease),
 * then clears D_80146325/battleModeState, calls func_801B3CCC(0) and
 * updateActiveRecordCounts; all paths run advanceWorkRecordsSequence,
 * updateWorkRecords and runFrameFinalizationServices, and completed paths set
 * frontMainState=2, frontPhaseIndexState=0 and D_80143BB0=0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void finishFrontRouteTransition(void) {
  u8* flag_state;
  u8* selection_state;
  u8 completed;
  u32 i;

  completed = 0;
  if (viewGateState == 0 && isEmiLoaderReady() != 0) {
    orderTableIndexState = 6;
    func_801C1400(0);
    resetPartyWorkRecords();
    flag_state = &D_80146325;
    D_80143F22 = 0;
    if ((*flag_state & 0x2) == 0) {
      applyViewHeightState(sampleMapHeight(renderPairXState, D_8014930C));
    }
    if ((*flag_state & 0x40) == 0 &&
        (battleStateMaskState & 0x8) == 0 &&
        frontSelection != 0xFF) {
      for (i = 0; i < 1376; i++) {
        routeCopySourceState[i] = routeCopyDestState[i];
      }
      selection_state = &frontSelection;
      setGuardedRowFlags(emiAudioChannelTable[D_80181EBA[(u16)(*selection_state * 4)]],
                         D_80181EBB[(u16)(*selection_state * 4)]);
      applySelectionRowParams((u16)emiAudioChannelTable[D_80181EBA[(u16)(*selection_state * 4)]],
                              D_80181EBB[(u16)(*selection_state * 4)], 0, 0);
      requestAudioGainIncrease((u16)emiAudioChannelTable[D_80181EBA[(u16)(*selection_state * 4)]],
                               D_80181EBB[(u16)(*selection_state * 4)], 100, 8);
    }
    D_80146325 = 0;
    battleModeState = 0;
    func_801B3CCC(0);
    updateActiveRecordCounts();
    completed = 1;
  }
  advanceWorkRecordsSequence();
  updateWorkRecords();
  runFrameFinalizationServices();
  if (completed != 0) {
    frontMainState = 2;
    frontPhaseIndexState = 0;
    D_80143BB0 = 0;
  }
}
