#include "bof3/ui/shop00_internal.h"

/* @source 0x801DFDF4
 * @behavior note-list sub-step handler reached as entry 0 of the sub-step table
 *           noteListSubstepTable, which dispatchUiSubTable4 dispatches with the UI sub-step byte
 *           D_80148652 as index: it first publishes the note-list panel state
 *           (the halfword panelCodeState = 0x36, the visibility byte cursorVisibleFlagState = 1,
 *           the published x halfword panelCursorXState = panelBaseXState +
 *           (1 - chargeArmedState) * 32 + 0xDE and the published y halfword
 *           panelCursorYState = panelBaseYState + 5), then plays cue 0x101 and toggles the
 *           work-block byte chargeArmedState when the pad state GAME_FRONT_PAD_STATE shares a
 *           bit with 0xA000.
 *           When the pad state shares the confirm mask confirmPadMaskState and that
 *           work-block byte is nonzero it plays cues 0x104 and 0x102, arms the
 *           list head counter D_801E625C with 0, calls setSlotGroupValue with
 *           (0, 0x58, 1, 0), and initializes the two 0x24-byte panel records
 *           anchored at notePanelModeState with the field run (7, 0xD, 2, -150, 0x74)
 *           for the first record and (7, 0xC, 2, 0x140, 0x3E) for the second,
 *           carrying the first rebuilt list entry shopFieldIndexTable[D_801E625C] into
 *           both selectedNoteEntryState and the selected-record byte D_801483A6 while the
 *           companion bytes D_801483A7 and D_801483A9 stay zero and D_801483A8
 *           takes 0xFF; it then advances the UI sub-step byte D_80148652 by one.
 *           A confirm with that work-block byte clear, and the cancel mask
 *           padCancelMaskState on its own, both play cue 0x106 and step the UI phase
 *           byte D_80148651 down by one. The work-block byte is reached through
 *           a signed pointer because the original reads it with a signed byte
 *           load for the published x offset, while the other readers of the
 *           same byte use lbu.
 * @status partial
 * @match 92.91
 * @residual The confirm arm exchanges a1 and a2 for the list index and first
 *           entry, beginning at instruction 64. The 0xFF load, sub-step
 *           increment and final stores also differ in order. The 0x20 frame
 *           and size match; 10 of 141 instructions differ.
 */
void publishNoteConfirmCancel(void) {
  u16* pad;
  s8*  flag;
  u8 firstEntry;
  u8 secondEntry;

  panelCodeState = 0x36;
  cursorVisibleFlagState = 1;
  flag = (s8*)&chargeArmedState;
  pad = &GAME_FRONT_PAD_STATE;
  panelCursorXState = panelBaseXState + (1 - *flag) * 32 + 0xDE;
  panelCursorYState = panelBaseYState + 5;

  if (*pad & 0xA000) {
    queueFrontendCue(0x101);
    *flag ^= 1;
  }

  if (*pad & confirmPadMaskState) {
    if (*flag != 0) {
      queueFrontendCue(0x104);
      queueFrontendCue(0x102);
      D_801E625C = 0;
      setSlotGroupValue(0, 0x58, 1, 0);
      notePanelKindState = 7;
      notePanelParamState = 0xD;
      notePanelRunState = 2;
      notePanelModeState[0] = 1;
      firstEntry = shopFieldIndexTable[D_801E625C];
      notePanelXState = -150;
      notePanelYState = 0x74;
      noteDetailParamState = 0xC;
      noteDetailKindState = 7;
      bateUiState = 2;
      D_8014839C = 1;
      selectedNoteEntryState = firstEntry;
      secondEntry = shopFieldIndexTable[D_801E625C];
      D_801483A8 = 0xFF;
      panelExtentXState = 0x140;
      D_801483A7 = 0;
      D_801483A9 = 0;
      D_80148652 = D_80148652 + 1;
      panelExtentYState = 0x3E;
      D_801483A6 = secondEntry;
      return;
    }
  } else if (!(*pad & padCancelMaskState)) {
    return;
  }
  queueFrontendCue(0x106);
  D_80148651 = D_80148651 - 1;
}
