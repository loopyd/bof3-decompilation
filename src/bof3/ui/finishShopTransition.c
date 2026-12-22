#include "bof3/ui/game00_internal.h"

extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern u8 emiLoaderState; /* @source 0x80146854 @kind data */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */
extern void initStreamSlot(u32 slot_id); /* @source 0x80161FDC @kind function */

/* @source 0x801983D8
 * @behavior Sets emiLoaderState to 0x20, starts family-0 stream slot
 * D_80145024 & 0x7F and polls isEmiLoaderReady while finalizing frames and
 * yielding; when D_80143F02 bit 0x10 is set, starts stream slot 600, polls
 * loader readiness again and calls seedTaskLabelBands; then sets frontMainState to
 * 2, clears frontPhaseIndexState and D_80143BB0, and runs front work services.
 * @status exact
 * @match 100.00
 * @residual none
 */
void finishShopTransition(void) {
  emiLoaderState = 0x20;
  initFamilyStreamSlot(D_80145024 & 0x7F, 0);
  while (isEmiLoaderReady() == 0) {
    runFrameFinalizationServices();
    yieldCallbackSlotScheduler(1);
  }
  if ((D_80143F02 & 0x10) != 0) {
    initStreamSlot(600);
    while (isEmiLoaderReady() == 0) {
      runFrameFinalizationServices();
      yieldCallbackSlotScheduler(1);
    }
    seedTaskLabelBands();
  }
  frontMainState = 2;
  frontPhaseIndexState = 0;
  D_80143BB0 = 0;
  runFrontWorkServices();
}
