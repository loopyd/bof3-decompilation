#include "bof3/ui/game00_internal.h"

extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern void copyPaletteBank(u32 bank); /* @source 0x8014E3A0 @kind function */
extern void initStreamSlot(u32 slot_id); /* @source 0x80161FDC @kind function */
extern s32 isEmiLoaderReady(void); /* @source 0x80162D00 @kind function */

/* @source 0x80198270
 * @behavior When signed byte D_8014865C selects a workRecordTable record whose
 * word at offset 0x18 equals 9, sets frontMainState to 2, clears frontPhaseIndexState and D_80143BB0,
 * conditionally applies the route resource selected from record byte 0x79,
 * updates the record anim byte, clears world flag 0x100 of D_80146258 and runs
 * front work services; otherwise starts stream slot 0x266, waits for the EMI
 * loader ready state while finalizing frames and yielding, copies palette banks
 * 1 and 2, sets paletteStageSerial to 1, runs front work services and advances
 * frontPhaseIndexState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void loadShopStream(void) {
  s8 index;
  struct GameWorkArea* work;
  u16* substate;

  index = D_8014865C;
  if (index >= 0) {
    work = &workRecordTable[index];
    g_game_work = work;
    if (work->unk_18 == 9) {
      frontMainState = 2;
      frontPhaseIndexState = 0;
      D_80143BB0 = 0;
      if ((work->unk_07 & 8) == 0) {
        work->route_index_08 = work->pad_76[3];
        selectRouteResource(g_game_work->route_index_08);
        *(u8*)&work->anim_state_74 |= 8;
      }
      *(u8*)&work->anim_state_74 &= 0xDF;
      D_80146258 &= 0xFEFF;
      runFrontWorkServices();
      return;
    }
  }
  initStreamSlot(0x266);
  while (isEmiLoaderReady() == 0) {
    runFrameFinalizationServices();
    yieldCallbackSlotScheduler(1);
  }
  copyPaletteBank(1);
  copyPaletteBank(2);
  paletteStageSerial = 1;
  runFrontWorkServices();
  substate = &frontPhaseIndexState;
  *substate = *substate + 1;
}
