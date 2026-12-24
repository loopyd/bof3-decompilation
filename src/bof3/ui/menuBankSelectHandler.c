#include "bof3/bof3.h"

extern u8 D_801D1774; /* @source 0x801D1774 @kind data */
extern u8 clutBank; /* @source 0x80144952 @kind data */
extern u8 uiOwnerModeState; /* @source 0x80148333 @kind data */
extern u16 panelBaseXState; /* @source 0x80148334 @kind data */
extern u16 panelBaseYState; /* @source 0x80148336 @kind data */
extern u8 selectedBankIndexState; /* @source 0x8014833A @kind data */
extern u8 D_8014833B; /* @source 0x8014833B @kind data */
extern u8 D_8014833C; /* @source 0x8014833C @kind data */
extern u16 panelCodeState; /* @source 0x80148340 @kind data */
extern s16 D_80148342; /* @source 0x80148342 @kind data */
extern u8 listPanelModeState; /* @source 0x80148354 @kind data */
extern u16 listPanelXState; /* @source 0x80148358 @kind data */
extern u16 listPanelYState; /* @source 0x8014835A @kind data */
extern u16 GAME_FRONT_PAD_STATE; /* @source 0x80145AA8 @kind data */
extern u16 confirmPadMaskState; /* @source 0x80145AC2 @kind data */
extern u16 padCancelMaskState; /* @source 0x80145AC4 @kind data */
extern u8 *equipmentCategoryIdsTable[]; /* @source 0x801C893C @kind data */
extern u8 fairySlotIndexState; /* @source 0x801448ED @kind data */
extern u8 fairyRecordStateTable[]; /* @source 0x801455CA @kind data */
extern u8 D_801455CB[]; /* @source 0x801455CB @kind data */
extern u8 D_801F294D; /* @source 0x801F294D @kind data */

/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);
extern void func_801AED54(s32 x, s32 y, s32 width, s32 height,
                          s32 arg4); /* @source 0x801AED54 */
extern s32 decodePadDirection(u32 mask); /* @source 0x8014E640 @kind function */
extern void queueFrontendCue(u16 cue); /* @source 0x8015DF18 @kind function */
extern u16 func_801666C8(u32 bank, u32 entry); /* @source 0x801666C8 */
extern u32 resolveTextHandle(u32 id); /* @source 0x801502D0 @kind function */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s32 x, s32 y, s32 arg2, s32 arg3,
                          u32 image);

/* @source 0x801D0D4C
 * @behavior Decrements the nonzero panel step byte, paints the sliding commu
 *           panel, and, while the UI mode is zero, updates a four-bank cursor
 *           over 128 entries in nine-entry pages. Publishes the cursor marker,
 *           plays direction cues, and waits for scrolling to finish before
 *           handling cancel or confirm. Cancel clears the marker, arms UI mode
 *           1 and advances the overlay step. Confirm rejects zero entries;
 *           otherwise it stores the selected entry and bank in the eight-byte
 *           slot selected by fairySlotIndexState and sets overlay step 4. A nonzero
 *           highlighted entry is converted by func_801666C8 and resolveTextHandle
 *           and drawn at (0x1D, 0x15). Handler word 2 of the run at 0x801D1758;
 *           takes no arguments and returns no value.
 * @status partial
 * @match 86.15
 * @residual Cursor base and start-value allocation differ; origin accesses
 *           rematerialize the fixed address instead of using cursor minus one.
 *           The paged-right arithmetic also reassociates. Best measured shape
 *           has 255 matching instructions and is 16 bytes longer than original.
 */
void menuBankSelectHandler(void) {
    s32 direction;
    u32 start;
    u8 column;
    u8 value;
    u8 *cursor;

    if (D_801D1774 != 0) {
        D_801D1774 = D_801D1774 - 1;
    }
    drawFramedTexturedPanel(0x14, (0x12 - D_801D1774 * 12) & 0xFFFE,
                  0x118, 0x13, 0xF2, clutBank);
    func_801AED54(0x16, 0x14 - D_801D1774 * 12, 0x113, 0xF, 0);
    if (uiOwnerModeState != 0) {
        return;
    }
    listPanelModeState = 1;
    listPanelXState = panelBaseXState + 7;
    listPanelYState = panelBaseYState + ((D_8014833C - D_8014833B) * 13 + 0x1A);
    direction = decodePadDirection(GAME_FRONT_PAD_STATE & 0xF00C);
    if (direction & 0x8000) {
        queueFrontendCue(0x101);
        panelCodeState = 0x32;
        selectedBankIndexState = selectedBankIndexState - 1;
        if ((s8)selectedBankIndexState < 0) {
            selectedBankIndexState = 3;
        }
    } else if (direction & 0x2000) {
        panelCodeState = 0x31;
        queueFrontendCue(0x101);
        selectedBankIndexState = selectedBankIndexState + 1;
        if (selectedBankIndexState >= 4) {
            selectedBankIndexState = 0;
        }
    }
    {
    u8 *pageCursor = &D_8014833C;
    start = *pageCursor;
    if (direction & 0x1000) {
        if (start != 0) {
            *pageCursor = start - 1;
        }
        if (*pageCursor < D_8014833B) {
            D_80148342 = 0xF0;
        }
    } else if (direction & 0x4000) {
        if (start < 0x7F) {
            *pageCursor = start + 1;
        }
        if (*pageCursor >= D_8014833B + 9) {
            D_80148342 = 0x10;
        }
    } else if (direction & 0x4) {
        column = FIELD_REF(u8, pageCursor, -1);
        if (column == 0) {
            *pageCursor = 0;
        } else if (column < 9) {
            *pageCursor = *pageCursor - column;
            FIELD_REF(u8, pageCursor, -1) = 0;
        } else {
            *pageCursor = *pageCursor - 9;
            FIELD_REF(u8, pageCursor, -1) = column - 9;
        }
    } else if (direction & 0x8) {
        u32 rightColumn = FIELD_REF(u8, pageCursor, -1);
        if (rightColumn == 0x77) {
            *pageCursor = 0x7F;
        } else if (rightColumn >= 0x6F) {
            *pageCursor = (*pageCursor + 0x77) - rightColumn;
            FIELD_REF(u8, pageCursor, -1) = 0x77;
        } else {
            *pageCursor = *pageCursor + 9;
            FIELD_REF(u8, pageCursor, -1) = rightColumn + 9;
        }
    }
    }
    cursor = &D_8014833C;
    if (start != *cursor) {
        queueFrontendCue(0x100);
    }
    if (D_80148342 != 0) {
        return;
    }
    if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
        listPanelModeState = 0;
        uiOwnerModeState = 1;
        queueFrontendCue(0x106);
        D_801F294D = D_801F294D + 1;
    } else if (GAME_FRONT_PAD_STATE & confirmPadMaskState) {
        value = equipmentCategoryIdsTable[selectedBankIndexState][*cursor];
        if (value == 0) {
            queueFrontendCue(0x107);
            return;
        }
        {
            u8 *slot;

            queueFrontendCue(0x105);
            slot = &fairySlotIndexState;
            fairyRecordStateTable[*slot * 8] = value;
            D_801455CB[*slot * 8] = selectedBankIndexState;
        }
        uiOwnerModeState = 1;
        listPanelModeState = 0;
        D_801F294D = 4;
    }
    value = equipmentCategoryIdsTable[selectedBankIndexState][D_8014833C];
    if (value != 0) {
        drawEncodedTextAt(0x1D, 0x15, 0, 0xFF,
                      resolveTextHandle(func_801666C8(selectedBankIndexState, value)));
    }
}
