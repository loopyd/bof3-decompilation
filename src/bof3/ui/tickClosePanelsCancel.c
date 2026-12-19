#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2474
 * @behavior shop sub-step handler reached as entry 1 of the three-entry
 *           sub-step table listPanelSubstepTable (the shipped word at 0x801E5D54 is this
 *           function), which the dispatcher dispatchUiSubTable7 indexes with the UI
 *           sub-step byte D_80148652. Every call first republishes the panel
 *           state: it arms the s16 cell panelCodeState with the selected
 *           field-record id selectedFieldRecordState plus 0x122 and copies the list cursor
 *           byte listPanelRowState (the byte the entry-0 sibling
 *           stepListItemOpen steps with the
 *           pad) into the slot byte listPanelSlotState. It then counts the
 *           shared frame timer phaseTimer down: a nonzero timer is decremented
 *           and the handler returns immediately. Once the timer reads zero and
 *           the pad state GAME_FRONT_PAD_STATE carries the cancel mask padCancelMaskState, it
 *           plays the main-exe cues 0x106 and 0x102 through the cue dispatcher
 *           queueFrontendCue, arms listPanelStepState with 2, returns both 0x24-byte panel
 *           records anchored at notePanelModeState to the state byte 1 that the opener
 *           initShopPanelRecords overwrites with 2 (notePanelRunState and bateUiState are that
 *           byte of the first and second record), re-arms the published slot
 *           byte listPanelSlotState with the 0x7F none sentinel that
 *           initializeShopUiState also uses, re-arms phaseTimer with 8 and
 *           advances the UI sub-step byte D_80148652 by one. A pad state
 *           without the cancel mask leaves the cue, panel, timer and sub-step
 *           cells untouched.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickClosePanelsCancel(void) {
  u8* timer;
  u8  value;

  panelCodeState = selectedFieldRecordState + 0x122;
  listPanelSlotState = listPanelRowState;
  /* The original keeps one phaseTimer base in a callee-saved register across
   * both cue calls and fills the closing jump delay slot with the countdown
   * store, so the cell is viewed through a plain pointer here: the volatile
   * ordering barriers of the declared cell would keep that store out of the
   * delay slot. */
  timer = (u8*)&phaseTimer;
  value = *timer;
  if (value != 0) {
    *timer = value - 1;
    return;
  }
  if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    queueFrontendCue(0x106);
    queueFrontendCue(0x102);
    listPanelStepState = 2;
    notePanelRunState = 1;
    bateUiState = 1;
    listPanelSlotState = 0x7F;
    *timer = 8;
    D_80148652 += 1;
  }
}
