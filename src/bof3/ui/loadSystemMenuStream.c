#include "bof3/ui/game00_internal.h"

extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern void copyPaletteBank(u32 bank); /* @source 0x8014E3A0 @kind function */
extern void initStreamSlot(u32 slot_id); /* @source 0x80161FDC @kind function */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */

/* @source 0x80198940
 * @behavior Sets front local mode 2, drains effectBusy through frame finalization
 * and scheduler yields, yields twice more, starts stream slot 613, waits for the
 * EMI loader to report ready, copies palette banks 1 and 2, sets paletteStageSerial
 * to 1 and advances frontPhaseIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void loadSystemMenuStream(void) {
  u16* substate;

  setFrontLocalMode(2);
  while (effectBusy != 0) {
    runFrameFinalizationServices();
    yieldCallbackSlotScheduler(1);
  }
  yieldCallbackSlotScheduler(1);
  yieldCallbackSlotScheduler(1);
  initStreamSlot(613);
  while (isEmiLoaderReady() == 0) {
    yieldCallbackSlotScheduler(1);
  }
  copyPaletteBank(1);
  copyPaletteBank(2);
  substate = &frontPhaseIndexState;
  paletteStageSerial = 1;
  *substate = *substate + 1;
}
