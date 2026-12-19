#include "bof3/ui/shop00_internal.h"

/* @source 0x801E032C
 * @behavior note-list sub-step handler reached as entry 3 of the sub-step table
 *           noteListSubstepTable, which dispatchUiSubTable4 dispatches with the UI sub-step byte
 *           D_80148652 as index: it first publishes the highlighted skill slot's
 *           ability halfword panelCodeState = the +0x12 field of the 0x14-byte
 *           ability record selected by the byte at fieldRecordSkillTable + 164 *
 *           D_801483A6 + D_801483A7, then, only while the panel-state byte
 *           bateUiState is zero, publishes the cursor cells (cursorVisibleFlagState = 1, the
 *           x halfword panelCursorXState = panelExtentXState + 7 and the y halfword
 *           panelCursorYState = panelExtentYState + 13 * D_801483A7 + 0x1A) and otherwise
 *           clears the visibility byte cursorVisibleFlagState. It then dispatches the
 *           direction decodePadDirection decodes from the pad state GAME_FRONT_PAD_STATE over
 *           the mask 0xF000: bit 0x1000 steps the ten-slot skill index
 *           D_801483A7 down and clamps it to zero, bit 0x4000 steps it up and
 *           clamps it to 9, and cue 0x100 plays when the index changed. When the
 *           pad state shares the confirm mask confirmPadMaskState it records the index in
 *           D_801483A8 and advances the sub-step byte D_80148652 by one; when
 *           the pad state carries the line 0x80 it hands the highlighted slot's
 *           ability id to checkAbilityGrant with character 0 and flag 1, clears the
 *           slot and plays cue 0x103, or plays cue 0x107 while the slot is
 *           empty. The cancel mask padCancelMaskState instead plays cues 0x102 and
 *           0x106, stores 2 into notePanelRunState, 4 into bateUiState and 1 into
 *           battleEffectModeState, sets D_801483A8 back to 0xFF and steps the sub-step byte
 *           down by one.
 * @status exact
 * @match 100.00
 * @residual none
 * Representation notes from the matching measurements: the two pointer locals
 * to D_801483A7 and the two record-base locals are required shapes, not
 * redundancy. The direction arms need the cell address in a register that dies
 * before the cue call, so the later reads of the same cell take their own
 * pointer (a single local assigned twice moved the first materialisation above
 * the direction call and swapped the saved-register pair, 157 of 173
 * instructions); spelling either record-base access through the other local
 * coalesced the two products and cost four instructions.
 */
void stepSkillHighlightedSkill(void) {
  s32 direction;
  u8  start;
  u8* cursor;
  u8* selection;
  u8* slot;
  u8* record;
  u8* slotBase;

  record = fieldRecordSkillTable + D_801483A6 * 164;
  panelCodeState = *(u16*)abilityObjects[record[D_801483A7]].control_12;

  if (bateUiState == 0) {
    cursorVisibleFlagState = 1;
    panelCursorXState = panelExtentXState + 7;
    panelCursorYState = panelExtentYState + (D_801483A7 * 13 + 0x1A);
  } else {
    cursorVisibleFlagState = 0;
  }

  direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0xF000);
  cursor = &D_801483A7;
  start = *cursor;

  if (direction & 0x1000) {
    *cursor = start - 1;
    if ((s8)*cursor < 0) {
      *cursor = 0;
    }
  } else if (direction & 0x4000) {
    *cursor = start + 1;
    if ((u8)*cursor >= 10) {
      *cursor = 9;
    }
  }

  selection = &D_801483A7;
  if (start != *selection) {
    queueFrontendCue(0x100);
  }

  D_801483A8 = 0xFF;
  slotBase = fieldRecordSkillTable + D_801483A6 * 164;
  slot = &slotBase[*selection];

  if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
    u8* step;
    queueFrontendCue(0x103);
    D_801483A8 = *selection;
    step = &D_80148652;
    (*step)++;
  } else if (GAME_FRONT_PAD_STATE & 0x80) {
    if (*slot != 0) {
      queueFrontendCue(0x103);
      checkAbilityGrant(*slot, 0, 1, 0);
      *slot = 0;
    } else {
      queueFrontendCue(0x107);
    }
  } else if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    u8* step;
    queueFrontendCue(0x102);
    queueFrontendCue(0x106);
    notePanelRunState = 2;
    bateUiState = 4;
    D_801483A8 = 0xFF;
    battleEffectModeState = 1;
    step = &D_80148652;
    (*step)--;
  }
}
