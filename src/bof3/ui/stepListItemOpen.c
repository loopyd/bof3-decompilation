#include "bof3/ui/shop00_internal.h"


/* Representation notes for the two sites that needed a probe before the first
 * exact measurement. The column-origin local is declared once per pad arm: one
 * shared `column` scored 194/201 instructions with the left arm's origin load
 * landing in a0 instead of the original's v1, and the per-arm locals scored
 * 201/201. The forward arm's new row is spelled through a one-use s32
 * intermediate, because the flat `(start + 8) - column` was reassociated into
 * `start - (column - 8)` and scored 199/201, while `start - column + 8` also
 * scored 199/201 with the same first difference.
 */
/* Shop state byte cleared on every call to this handler. No other source of
 * this target reads it and its role is not recovered, so it stays
 * address-anchored; the generated undefined-symbol list carries the address,
 * so no target-map row is added.
 * @source 0x8014845A @kind unknown */
extern u8 D_8014845A;
extern void initShopPanelRecords(void); /* @source 0x801E2724 */

/* @source 0x801E2150
 * @behavior shop sub-step handler reached as entry 0 of the three-entry
 *           sub-step table listPanelSubstepTable (the shipped word at 0x801E5D50 is this
 *           function), which the dispatcher dispatchUiSubTable7 indexes with the UI
 *           sub-step byte D_80148652. Every call first republishes the list
 *           cursor: it arms the s16 panel-state cell panelCodeState with 0x32,
 *           raises the cursor-visible flag cursorVisibleFlagState, clears the state byte
 *           D_8014845A, publishes the x halfword panelCursorXState as the panel x
 *           origin listPanelXState plus 4 and the y halfword panelCursorYState as the
 *           panel y origin listPanelYState plus 13 times the row offset
 *           listPanelRowState - listPanelColumnState plus 0x1A. It then
 *           reads the pad direction decodePadDirection returns for the mask 0xF00C
 *           of the pad state GAME_FRONT_PAD_STATE: bit 0x1000 decrements the cursor row
 *           unless it is already zero and arms the scroll byte listPanelScrollState with
 *           0xF0 when the row ends up above the column origin listPanelColumnState; bit
 *           0x4000 increments the row while it stays below 16 and arms the
 *           scroll byte with 0x10 once the row reaches nine past that origin;
 *           bit 0x4 moves the row and the origin one column back (to row 0 when
 *           the origin is already zero, back by the origin when it is still
 *           below nine, and back by nine from both cells otherwise); bit 0x8 is
 *           the mirror move one column forward (row 16 when the origin sits at
 *           8, otherwise the row position of that column with the origin set to
 *           8). It plays cue 0x100 when the row changed and returns while the
 *           scroll byte is nonzero. Otherwise, when the pad state carries the
 *           confirm mask confirmPadMaskState it rejects an empty selection (the
 *           selection byte selectedFieldRecordState already at 0xFF) with cue 0x107 and
 *           returns; a real selection instead plays the cues 0x103 and 0x102,
 *           runs the panel opener initShopPanelRecords, arms the panel step byte
 *           listPanelStepState with 3, drops the cursor-visible flag, re-arms the frame
 *           timer phaseTimer with 8 and advances the UI sub-step byte by one.
 *           When the pad state carries the cancel mask padCancelMaskState instead it
 *           plays the cues 0x106 and 0x102, arms the shop mode byte uiOwnerModeState
 *           with 1 and the panel step byte with 1, drops the cursor-visible
 *           flag, re-arms phaseTimer with 10, clears the UI sub-step byte and
 *           advances the UI phase byte D_80148651 by one.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepListItemOpen(void) {
  s32 direction;
  u8  start;

  panelCodeState = 0x32;
  cursorVisibleFlagState = 1;
  D_8014845A = 0;
  panelCursorXState = listPanelXState + 4;
  panelCursorYState = listPanelYState + (listPanelRowState - listPanelColumnState) * 13 + 0x1A;

  direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0xF00C);
  start = listPanelRowState;

  if (direction & 0x1000) {
    if (start != 0) {
      listPanelRowState = start - 1;
    }
    if (listPanelRowState < listPanelColumnState) {
      listPanelScrollState = 0xF0;
    }
  } else if (direction & 0x4000) {
    if (start < 0x10) {
      listPanelRowState = start + 1;
    }
    if (listPanelRowState >= listPanelColumnState + 9) {
      listPanelScrollState = 0x10;
    }
  } else if (direction & 0x4) {
    u8 column = listPanelColumnState;

    if (column == 0) {
      listPanelRowState = 0;
    } else if (column < 9) {
      listPanelRowState = start - column;
      listPanelColumnState = 0;
    } else {
      listPanelRowState = start - 9;
      listPanelColumnState = column - 9;
    }
  } else if (direction & 0x8) {
    u8  column = listPanelColumnState;
    s32 next;

    if (column == 8) {
      listPanelRowState = 0x10;
    } else {
      next = start + 8;
      listPanelRowState = next - column;
      listPanelColumnState = 8;
    }
  }

  if (start != listPanelRowState) {
    queueFrontendCue(0x100);
  }
  if (listPanelScrollState != 0) {
    return;
  }

  if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
    if (selectedFieldRecordState != 0xFF) {
      queueFrontendCue(0x103);
      queueFrontendCue(0x102);
      initShopPanelRecords();
      listPanelStepState = 3;
      cursorVisibleFlagState = 0;
      phaseTimer = 8;
      D_80148652 += 1;
    } else {
      queueFrontendCue(0x107);
    }
  } else if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    queueFrontendCue(0x106);
    queueFrontendCue(0x102);
    uiOwnerModeState = 1;
    listPanelStepState = 1;
    cursorVisibleFlagState = 0;
    phaseTimer = 10;
    D_80148652 = 0;
    D_80148651 += 1;
  }
}
