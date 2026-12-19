#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D0DD4
 * @behavior handles the pad selector of the master-list entry action: when the
 *           shared pad-state word at 0x80145AA8 shares a bit with the
 *           0x80145AC2 mask it compares the owner byte of the 164-byte record
 *           selected by the entryCursorStepState step against masterIndex: the cue-0x107
 *           path runs when the record already belongs to masterIndex and the
 *           flag is clear or when it does not and the flag is set, and the
 *           other path queues cue 0x104, clears alternateEntryState and
 *           advances the handler index; when the word instead shares a bit
 *           with the 0x80145AC4 mask it sets alternateEntryState, queues cues 0x102 and
 *           0x106 and stores handler index 4; when neither mask matches, the
 *           decodePadDirection direction result's 0x1000 bit steps the entryCursorStepState
 *           step byte down (wrapping to the D_80146254 limit) and its 0x4000
 *           bit steps it up (wrapping to 0), each queueing cue 0x100. It then
 *           draws every one of the D_80146254 0x140-byte-stride records at
 *           0x80145FCC through renderMasterListRow and renderMasterSummaryPanel, emits the panel
 *           rectangle through renderSelectedEntryBorder and the shared panel strip through
 *           renderPanelStrip, and draws the texture whose handle is the main-RAM
 *           base 0x80010000 plus the encodedTextOffsetTable offset-table entry selected by
 *           the argument through drawEncodedTextAt.
 * @status exact
 * @match 100.00
 * @residual none
 */
void updateEntrySelectPanel(u16 action, s32 flag) {
  s32 direction;
  s32 index;
  s32 offset;
  u8 value;

  value = flag;
  direction = decodePadDirection(GAME_FRONT_PAD_STATE[0] & 0x5000);

  if (GAME_FRONT_PAD_STATE[0] & confirmPadMaskState) {
    offset = characterIndexTable[entryCursorStepState * 0x140] * 164;
    /* The two ownership comparisons below are the two ways into the shared
     * cue-0x107 path (owner matches with the flag clear, owner differs with the
     * flag set); the compiler loads the selected record's owner byte once and
     * folds the pair into the original's single owner test followed by the flag
     * test, so the cue-0x104 path stays the sole else arm. */
    if ((masterRecordOwnerTable[offset] == masterIndex && value == 0) ||
        (masterRecordOwnerTable[offset] != masterIndex && value != 0)) {
      game_queue_frontend_cue(0x107);
    } else {
      game_queue_frontend_cue(0x104);
      alternateEntryState = 0;
      handlerIndexState = handlerIndexState + 1;
    }
  } else if (GAME_FRONT_PAD_STATE[0] & padCancelMaskState) {
    alternateEntryState = 1;
    game_queue_frontend_cue(0x102);
    game_queue_frontend_cue(0x106);
    handlerIndexState = 4;
  } else if (direction & 0x1000) {
    if (entryCursorStepState != 0) {
      entryCursorStepState = entryCursorStepState - 1;
    } else {
      entryCursorStepState = D_80146254 - 1;
    }
    game_queue_frontend_cue(0x100);
  } else if (direction & 0x4000) {
    if (entryCursorStepState == D_80146254 - 1) {
      entryCursorStepState = 0;
    } else {
      entryCursorStepState = entryCursorStepState + 1;
    }
    game_queue_frontend_cue(0x100);
  }

  for (index = 0; index < D_80146254; index++) {
    renderMasterListRow(0x11, 0x3E + index * 0x36, characterIndexTable[index * 0x140], index);
    renderMasterSummaryPanel(0x89, 0x3E + index * 0x36, characterIndexTable[index * 0x140]);
  }

  renderSelectedEntryBorder(0x11, (entryCursorStepState * 0x36 + 0x3E) & 0xFFFE, 0x110, 0x34, 1, 6);
  renderPanelStrip(0x14, 0x10, 0x118, 0x13, clutBank);
  drawEncodedTextAt(0x1B, 0x13, 0, 0xFF,
                0x80010000u + ((u16*)0x80010000)[action & 0xFFFF]);
}
