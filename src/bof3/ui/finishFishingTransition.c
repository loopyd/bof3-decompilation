#include "bof3/ui/game00_internal.h"

extern u8 emiLoaderState; /* @source 0x80146854 @kind data */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */
extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern u16 savedWorldIdState; /* @source 0x80143F04 @kind data */
extern u32 savedContextXState; /* @source 0x80143F08 @kind data */
extern u32 savedContextYState; /* @source 0x80143F0C @kind data */

/* @source 0x801985C8
 * @behavior Sets emiLoaderState and the D_8014625A bit 0x40 flag, starts family
 * 0 stream slot D_80145024 & 0x7F and polls loader readiness while running
 * AREA030 runFishingFrameServices and yielding, starts/stops selection FX
 * around mode 0 and effectBusy draining, resolves the saved selection context,
 * and sets frontMainState=1 / frontPhaseIndexState=0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void finishFishingTransition(void) {
  emiLoaderState = 0x20;
  D_8014625A |= 0x40;
  initFamilyStreamSlot(D_80145024 & 0x7F, 0);
  while (isEmiLoaderReady() == 0) {
    runFishingFrameServices();
    yieldCallbackSlotScheduler(1);
  }
  if (frontSelection != 0xFF && D_80143F1F != frontSelection) {
    startSelectionFx(D_80181EBA[frontSelection * 4],
                     D_80181EBB[frontSelection * 4], 100, 16);
  }
  setFrontLocalMode(0);
  while (effectBusy != 0) {
    runFishingFrameServices();
    yieldCallbackSlotScheduler(1);
  }
  resolveFrontSelection(savedWorldIdState, savedContextXState,
                        savedContextYState, 4);
  if (frontSelection != 0xFF && D_80143F1F != frontSelection) {
    stopSelectionFx(D_80181EBA[frontSelection * 4],
                    D_80181EBB[frontSelection * 4]);
  }
  frontMainState = 1;
  frontPhaseIndexState = 0;
}
