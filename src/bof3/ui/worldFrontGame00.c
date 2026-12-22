#include "bof3/ui/game00_internal.h"

extern void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */

/* @behavior advances the world-front state machine, coordinating selection
 * transitions, front effects, and shared scenario updates.
 * @source 0x80197378
 * @status exact
 * @match 100.00
 * @residual none
 */
void updateStateMachine(void) {
  u32* counter;

  callSceneHandlerState();
  runFrontWorkServices();

  switch (D_80143BB0) {
    case 0:
      break;
    case 1:
      setFrontLocalMode(2);
      waitTransition(0);
      frontMainState = 3;
      frontPhaseIndexState = 0;
      break;
    case 2:
      frontMainState = 4;
      break;
    case 3:
      D_801462E0 = 0;
      D_801462E1 = 0;
      battleDispatchStep = 0;
      D_80145E9B[0] = 0;
      D_80145FDB = 0;
      D_8014611B = 0;
      counter = &D_8014502C;
      frontMainState = 5;
      frontPhaseIndexState = 0;
      (*counter)++;
      break;
    case 4:
      frontMainState = 6;
      break;
    case 5: {
      u8 selection;

      D_8014625A |= 0x40;
      selection = frontSelection;
      if (selection != 0xff && D_80143F1F != selection) {
        startSelectionFx(D_80181EBA[selection * 4], D_80181EBB[selection * 4], 100,
                      16);
      }
      if (pendingEntryModeState != 0xff) {
        setFrontLocalMode(pendingEntryModeState);
        waitTransition(0);
      }
      selection = frontSelection;
      if (selection != 0xff && D_80143F1F != selection) {
        stopSelectionFx(D_80181EBA[selection * 4], D_80181EBB[selection * 4]);
      }
      frontMainState = 1;
      break;
    }
    case 6:
      D_80148650 = 6;
      D_8014865C = -1;
      D_80148651 = 0;
      D_80148652 = 0;
      frontMainState = 7;
      frontPhaseIndexState = 0;
      break;
    case 7:
      frontMainState = 9;
      frontPhaseIndexState = 0;
      D_80148650 = 0;
      D_80148651 = 0;
      D_80148652 = 0;
      break;
    case 8:
      frontMainState = 10;
      frontPhaseIndexState = 0;
      D_80148650 = 0;
      D_80148651 = 0;
      D_80148652 = 0;
      break;
    case 9:
      D_8014626C = 1;
      D_8014626D = 0;
      D_8014626E = 0;
      D_8014626F = 0;
      D_80146270 = 0;
      frontMainState = 11;
      break;
  }
}

/* @behavior dispatches one of two world-front updates from the current
 * sub-state, then ticks the shared waiting path.
 * @source 0x80198170
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorldUpdate(void) {
  if (frontPhaseIndexState == 0) {
    adjustPairedValuesMask();
  } else {
    updateWorldPosition();
  }
  runFrameFinalizationServices();
}

/* @behavior runs the shared world-front update.
 * @source 0x801981B4
 * @status exact
 * @match 100.00
 * @residual none
 */
void updateWorld(void) {
  adjustPairedValuesMask();
}
