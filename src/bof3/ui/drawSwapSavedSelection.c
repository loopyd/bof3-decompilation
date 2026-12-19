#include "bof3/ui/shop00_internal.h"

/* @source 0x801DE4C8
 * @behavior phase handler at entry 2 of the shop phase table listSelectionPhaseTable, which
 *           the dispatcher dispatchUiPhaseTable4 indexes with the UI phase byte
 *           D_80148651: it draws the slot list with its selection cursors
 *           through renderShopListCursors, then submits the shop
 *           panel row through drawEncodedTextAt at 0x1A by 0x14 with the texture
 *           0x60 while the published saved-selection id D_801E6254 still holds
 *           the 0xFF no-selection sentinel, and with 0x61 plus that id's
 *           164-byte field record characterRecordTable[164 * fieldRecordIndexTable[id]] through
 *           func_8016620C(0, 5, record) once a saved id exists. It then reads
 *           the pad direction decodePadDirection returns for the 0xF000 mask of the
 *           pad state GAME_FRONT_PAD_STATE and the visible-list length func_801BDB7C(0):
 *           a 0x8000 or 0x2000 direction while the off-screen list D_801E6250
 *           holds a slot flips the cursor kind byte D_80148658 between the
 *           visible id list and the off-screen one, and the cursor slot byte
 *           D_80148659 is then clamped to the last slot of whichever list that
 *           kind selects. Direction bit 0x1000 decrements the slot byte and
 *           wraps it to that list's last slot once it turns negative, while bit
 *           0x4000 increments it and wraps it back to zero once it passes the
 *           last slot; when either step moved the cursor pair the handler plays
 *           the cue 0x100. When the pad state shares the confirm mask
 *           confirmPadMaskState it plays cue 0x103 and copies the cursor into the saved
 *           pair D_8014865A/selectionSlotIndexState while that pair still holds the 0x7F
 *           sentinel, and otherwise publishes the id swapSelectionIds returns
 *           into D_801E6254, plays cue 0x107 for a real id or cue 0x103 for the
 *           0xFF sentinel, and re-arms the saved pair with 0x7F. When the pad
 *           state shares the cancel mask padCancelMaskState instead it plays cue 0x106
 *           and clears the saved pair, or, with nothing saved, clears the UI
 *           sub-step byte D_80148652, increments the UI phase byte D_80148651
 *           and switches the frontend-local mode through setFrontLocalMode with
 *           the constant 2.
 * @status partial
 * @match 87.61
 * @residual The 0x4000 increment arm schedules six instructions shorter than
 *           the original: this candidate keeps the incremented byte in a live
 *           pointer local, so psyq fills both load-delay slots and the branch
 *           delay slot and rematerializes the (s8) cast once per arm, while the
 *           original leaves a nop after each of its two byte loads and one more
 *           after the kind branch and carries a single sign extension into both
 *           comparisons. The arithmetic, both list bounds and both wrap stores
 *           agree; every other instruction of the function matches, and the
 *           branch displacements that follow the arm are the same branches
 *           shifted by the same delta. Thirteen further clean-C spellings of
 *           that arm (a shared sign-extended local, plain cell comparison, one
 *           increment per arm and a per-arm array view among them) measured
 *           between 183 and 200 matched instructions with the arm unmoved, so
 *           the residual is scheduling, not expression.
 */
void drawSwapSavedSelection(void) {
  s32 direction;
  u8 count;
  u8 kind;
  u8 slot;
  u8 index;

  renderShopListCursors();
  if (D_801E6254 == 0xFF) {
    drawEncodedTextAt(0x1A, 0x14, 0, 0xFF, resolveTextHandle(0x60));
  } else {
    func_8016620C(0, 5, (u32)(characterRecordTable + 164 * fieldRecordIndexTable[D_801E6254]));
    drawEncodedTextAt(0x1A, 0x14, 0, 0xFF, resolveTextHandle(0x61));
  }

  direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0xF000);
  count = func_801BDB7C(0);
  kind = shopWorkBlockState[2];
  slot = shopWorkBlockState[3];

  if (direction & 0xA000) {
    if (D_801E6250 != 0) {
      shopWorkBlockState[2] = kind ^ 1;
    }
  }

  if (D_80148658 == 0) {
    if (count - 1 < D_80148659) {
      D_80148659 = count - 1;
    }
  } else {
    if (D_801E6250 - 1 < D_80148659) {
      D_80148659 = D_801E6250 - 1;
    }
  }

  if (direction & 0x1000) {
    u8* cur;

    cur = &shopWorkBlockState[3];
    index = *cur - 1;
    *cur = index;
    if ((s8)index < 0) {
      if (D_80148658 == 0) {
        index = count - 1;
      } else {
        index = D_801E6250 - 1;
      }
      *cur = index;
    }
  } else if (direction & 0x4000) {
    u8* cur;

    cur = &shopWorkBlockState[3];
    index = *cur + 1;
    *cur = index;
    if (D_80148658 == 0) {
      if ((s8)index > count - 1) {
        D_80148659 = 0;
      }
    } else {
      if ((s8)index > D_801E6250 - 1) {
        D_80148659 = 0;
      }
    }
  }

  if (kind != shopWorkBlockState[2] || slot != shopWorkBlockState[3]) {
    queueFrontendCue(0x100);
  }

  if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
    if (PSX_REF(s8, (u32)&D_8014865A) == 0x7F) {
      queueFrontendCue(0x103);
      PSX_REF(s8, (u32)&D_8014865A) = shopWorkBlockState[2];
      selectionSlotIndexState = shopWorkBlockState[3];
    } else {
      D_801E6254 = swapSelectionIds();
      queueFrontendCue(D_801E6254 == 0xFF ? 0x103 : 0x107);
      D_8014865A = 0x7F;
      selectionSlotIndexState = 0x7F;
    }
  } else if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
    queueFrontendCue(0x106);
    if (PSX_REF(s8, (u32)&D_8014865A) != 0x7F) {
      PSX_REF(s8, (u32)&D_8014865A) = 0x7F;
      selectionSlotIndexState = 0x7F;
    } else {
      D_80148652 = 0;
      D_80148651 += 1;
      setFrontLocalMode(2);
    }
  }
}
