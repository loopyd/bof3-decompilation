#include "bof3/ui/shop00_internal.h"

/* @source 0x801E09F4
 * @behavior shop command-row sub-step handler reached as entry 6 of the
 *           sub-step table noteListSubstepTable, which dispatchUiSubTable4 dispatches with the
 *           UI sub-step byte D_80148652 as index: it republishes the selector
 *           frame (the ability-record halfword panelCodeState = 0x18, the x
 *           halfword panelCursorXState = commandOriginXState + 5 and the y halfword
 *           panelCursorYState = commandOriginYState + 16 * commandRowIndexState + 0x1A), then steps the
 *           three-value row index commandRowIndexState with the direction bits of the
 *           pad state GAME_FRONT_PAD_STATE masked by 0x5000: bit 0x1000 decrements the
 *           index and wraps a decrement below zero back to 2, bit 0x4000
 *           increments it and wraps a count above two back to zero, and both
 *           arms play cue 0x101. When the pad state then shares the confirm
 *           mask confirmPadMaskState it plays cue 0x103 and either, for the zero row,
 *           clears the selector flag commandSelectorFlagState and advances the UI sub-step
 *           byte D_80148652, or dispatches the row index as a command id
 *           through the shop command handler table; when it shares the cancel
 *           mask padCancelMaskState instead it plays cues 0x102 and 0x106, clears the
 *           mode byte shopCommandModeState, stores 4 in battleEffectModeState and steps the UI
 *           phase byte D_80148651 back by two.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepShopCommandSubstep(void) {
  s32 direction;
  s32 row;
  u8* step;
  u8 value;
  u8* phase;
  u8 next;

  panelCodeState = 0x18;
  panelCursorXState = (u16)commandOriginXState + 5;
  panelCursorYState = (u16)commandOriginYState + (commandRowIndexState * 16 + 0x1A);
  direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0x5000);

  if (direction & 0x1000) {
    queueFrontendCue(0x101);
    commandRowIndexState = commandRowIndexState - 1;
    if ((s8)commandRowIndexState < 0) {
      commandRowIndexState = 2;
    }
  } else if (direction & 0x4000) {
    queueFrontendCue(0x101);
    commandRowIndexState = commandRowIndexState + 1;
    if (commandRowIndexState >= 3) {
      commandRowIndexState = 0;
    }
  }

  if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
    queueFrontendCue(0x103);
    row = commandRowIndexState;
    if ((u8)row == 0) {
      step = &D_80148652;
      value = *step;
      commandSelectorFlagState = row;
      *step = value + 1;
    } else {
      dispatchCommand(row);
    }
  } else if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    queueFrontendCue(0x102);
    queueFrontendCue(0x106);
    shopCommandModeState = 0;
    phase = &D_80148651;
    next = *phase;
    battleEffectModeState = 4;
    *phase = next - 2;
  }
}
