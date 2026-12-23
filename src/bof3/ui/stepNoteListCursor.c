#include "bof3/ui/shop00_internal.h"

/* @source 0x801E0BAC
 * @behavior note-list sub-step handler reached as entry 7 of the sub-step table
 *           noteListSubstepTable, which dispatchUiSubTable4 dispatches with the UI sub-step byte
 *           D_80148652 as index: it first republishes the cursor state
 *           (cursorVisibleFlagState = 1, the x halfword panelCursorXState = noteOriginXState, the y
 *           halfword panelCursorYState = noteOriginYState + 13 * (D_801483CB -
 *           D_801483CA) + 0x1A, and the ability-record halfword panelCodeState =
 *           the +0x12 field of the 0x14-byte ability record selected by the
 *           note-bank byte skillNotesBankTable[D_801483CB]), then dispatches the
 *           direction returned by decodePadDirection over the mask 0x500C. Bit
 *           0x1000 steps the flat cursor index D_801483CB down unless it is
 *           already zero and arms the scroll byte D_801483CD with 0xF0 when the
 *           cursor ends up above the row origin D_801483CA; bit 0x4000 steps
 *           the cursor up where it stays below 0x7F and arms the same byte with
 *           0x10 once the cursor reaches nine past the origin. Bit 0x4 moves the
 *           cursor and the origin one column back: to 0 when the origin is
 *           already zero, back by the origin when the origin is still below
 *           nine, and back by nine from both cells otherwise. Bit 0x8 is the
 *           mirror move forward: with the origin at the last column 0x77 it puts
 *           the cursor at 0x7F, with the origin at or past 0x6F it puts the
 *           cursor at the row position of that last column and sets the origin
 *           to 0x77, and otherwise it steps both cells forward by nine. It then
 *           plays cue 0x100 when the cursor changed, and returns while the
 *           scroll byte is nonzero. Otherwise, when the pad state GAME_FRONT_PAD_STATE
 *           shares the confirm mask confirmPadMaskState, it records the note-bank slot
 *           under the cursor in the pending-slot byte D_801483CC and plays cue
 *           0x103 while that bank byte is nonzero, plays cue 0x107 and records
 *           nothing while it is zero, and with a slot already recorded it plays
 *           cue 0x103 and exchanges the bank bytes skillNotesBankTable[D_801483CC] and
 *           skillNotesBankTable[D_801483CB] before clearing the pending byte to 0xFF.
 *           When the pad state shares the cancel mask padCancelMaskState instead it
 *           plays cue 0x106 and, with no slot recorded, sets commandSelectorFlagState to 0xFF
 *           and steps the UI sub-step byte D_80148652 down by one, or otherwise
 *           just clears the pending byte.
 *           The confirm arm uses the pending byte at cursor + 1, while cancel
 *           addresses it directly. A shared scroll guard with the paired view
 *           matched 209/223 instructions (916 bytes); checking after the cue
 *           and separately on the unchanged path preserves the cursor base.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepNoteListCursor(void) {
  s32 direction;
  u16 skillValue;
  u8  start;
  u8  column;
  u8  value;
  u8  pending;
  typedef struct {
    u8 index;
    u8 pending;
  } NoteCursor;
  NoteCursor* cursor;
  u8* subStep;
  s32 base;

  skillValue = *(u16*)abilityObjects[skillNotesBankTable[D_801483CB]].control_12;
  cursorVisibleFlagState = 1;
  panelCursorXState = noteOriginXState;
  panelCodeState = skillValue;
  panelCursorYState = noteOriginYState + ((D_801483CB - D_801483CA) * 13 + 0x1A);

  direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0x500C);
  start = D_801483CB;

  if (direction & 0x1000) {
    if (start != 0) {
      D_801483CB = start - 1;
    }
    if (D_801483CB < D_801483CA) {
      D_801483CD = 0xF0;
    }
  } else if (direction & 0x4000) {
    if (start < 0x7F) {
      D_801483CB = start + 1;
    }
    if (D_801483CB >= D_801483CA + 9) {
      D_801483CD = 0x10;
    }
  } else if (direction & 0x4) {
    column = D_801483CA;
    if (column == 0) {
      D_801483CB = 0;
    } else if (column < 9) {
      D_801483CB = start - column;
      D_801483CA = 0;
    } else {
      D_801483CB = start - 9;
      D_801483CA = column - 9;
    }
  } else if (direction & 0x8) {
    u8 last = D_801483CA;
    if (last == 0x77) {
      D_801483CB = 0x7F;
    } else if (last >= 0x6F) {
      base = start + 0x77;
      D_801483CB = base - last;
      D_801483CA = 0x77;
    } else {
      D_801483CB = start + 9;
      D_801483CA = last + 9;
    }
  }

  cursor = (NoteCursor*)&D_801483CB;
  if (start != cursor->index) {
    queueFrontendCue(0x100);
    if (D_801483CD != 0) {
      return;
    }
  } else if (D_801483CD != 0) {
    return;
  }

  if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
    if (cursor->pending == 0xFF) {
      value = skillNotesBankTable[cursor->index];
      if (value != 0) {
        queueFrontendCue(0x103);
        cursor->pending = cursor->index;
      } else {
        queueFrontendCue(0x107);
      }
    } else {
      queueFrontendCue(0x103);
      value = skillNotesBankTable[cursor->index];
      pending = skillNotesBankTable[cursor->pending];
      skillNotesBankTable[cursor->pending] = value;
      skillNotesBankTable[cursor->index] = pending;
      cursor->pending = 0xFF;
    }
  } else if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    queueFrontendCue(0x106);
    if (D_801483CC == 0xFF) {
      commandSelectorFlagState = 0xFF;
      subStep = &D_80148652;
      *subStep -= 1;
    } else {
      D_801483CC = 0xFF;
    }
  }
}
