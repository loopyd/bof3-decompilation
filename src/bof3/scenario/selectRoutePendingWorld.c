#include "bof3/scenario/scena16_internal.h"

/* @behavior routes the primary SCENA16 area path from the pending world id
 * D_80143F00, read with an unsigned halfword load before the frame is set up:
 * world 2 runs stageRoutePath2Setup and world 4 runs stateRouteEffectRearm, both
 * leaving GAME_FRONT_POPUP_STATE = 1; world 0x1F runs stateRouteChannelArm and leaves
 * GAME_FRONT_POPUP_STATE = 0. Every other world id keeps GAME_FRONT_POPUP_STATE unchanged. All paths then
 * store 2 in the secondary route byte D_80146872, which is also the value the two
 * shared `GAME_FRONT_POPUP_STATE = 1` arms carry into that store through the shared exit
 * block.
 * @source 0x801F6D90
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectRoutePendingWorld(void) {
  switch (D_80143F00) {
    case 2:
      stageRoutePath2Setup();
      GAME_FRONT_POPUP_STATE = 1u;
      break;

    case 4:
      stateRouteEffectRearm();
      GAME_FRONT_POPUP_STATE = 1u;
      break;

    case 0x1f:
      stateRouteChannelArm();
      GAME_FRONT_POPUP_STATE = 0u;
      break;
  }

  D_80146872 = 2;
}
