#include "bof3/ui/game00_internal.h"

extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern u8 emiLoaderState; /* @source 0x80146854 @kind data */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */

/* @source 0x801989FC
 * @behavior Yields twice, sets the shared EMI loader state byte to 0x20, starts
 * family-0 stream slot D_80145024 & 0x7F, waits for the loader ready state while
 * yielding, sets front local mode 3, drains effectBusy through frame
 * finalization/yields, sets frontMainState to 2, clears frontPhaseIndexState and D_80143BB0,
 * and runs front work services.
 * @status exact
 * @match 100.00
 * @residual none
 */
void finishSystemMenuTransition(void) {
  yieldCallbackSlotScheduler(1);
  yieldCallbackSlotScheduler(1);
  emiLoaderState = 0x20;
  initFamilyStreamSlot(D_80145024 & 0x7F, 0);
  while (isEmiLoaderReady() == 0) {
    yieldCallbackSlotScheduler(1);
  }
  setFrontLocalMode(3);
  while (effectBusy != 0) {
    runFrameFinalizationServices();
    yieldCallbackSlotScheduler(1);
  }
  frontMainState = 2;
  frontPhaseIndexState = 0;
  D_80143BB0 = 0;
  runFrontWorkServices();
}
