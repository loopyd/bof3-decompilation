#include "bof3/ui/game00_internal.h"

extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern void copyPaletteBank(u32 bank); /* @source 0x8014E3A0 @kind function */
extern void initStreamSlot(u32 slot_id); /* @source 0x80161FDC @kind function */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */
extern void drainEffectBusy(u8 arg0); /* @source 0x80198C38 @kind function */
extern u8 findActiveAudioRow(u8* out_group, u8* out_row); /* @source 0x8015D660 @kind function */
extern u16 frontCueLevelState; /* @source 0x80143F20 @kind data */
extern u8 phaseTimer; /* @source 0x80148654 @kind data */

/* @source 0x80197620
 * @behavior Starts the STATUS.EMI stream slot 617, waits for EMI readiness
 * with callback yields, copies palette banks 1 and 2, publishes palette and
 * status phase bytes, drains effect busy, conditionally runs the cue
 * selection path when frontCueLevelState is 110, and advances frontPhaseIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void loadStatusStream(void) {
  u16* substate;

  initStreamSlot(617);
  while (isEmiLoaderReady() == 0) {
    yieldCallbackSlotScheduler(1);
  }
  copyPaletteBank(1);
  copyPaletteBank(2);
  do {
    paletteStageSerial = 1;
    D_80148650 = 0;
    phaseTimer = 3;
  } while (0);
  setFrontLocalMode(3);
  drainEffectBusy(1);
  if (frontCueLevelState == 110) {
    u8 group;
    u8 row;

    if (findActiveAudioRow(&group, &row) == 0) {
      startSelectionFx(group, row, 20, 16);
    }
  }
  substate = &frontPhaseIndexState;
  *substate = *substate + 1;
}
