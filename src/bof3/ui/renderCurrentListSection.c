#include "bof3/bof3.h"

/* This overlay's three section row counts and row cursor at the tail of the
 * data run based at 0x801D1950. The counts sit in the payload bytes at
 * 0x801D19F0 through 0x801D19F2 and the cursor byte at 0x801D19F4; step 0 of
 * the same overlay handler run fills the three counts and clears the cursor. */
extern u8 D_801D19F0[]; /* @source 0x801D19F0 @kind data */
extern u8 D_801D19F1; /* @source 0x801D19F1 @kind data */
extern u8 D_801D19F2; /* @source 0x801D19F2 @kind data */
extern u8 D_801D19F4; /* @source 0x801D19F4 @kind data */

/* Shared main-RAM cells outside every overlay payload: 0x80145AA8 is the
 * pressed-pad-state halfword, 0x80145AC2 its confirm mask and 0x80145AC4 its
 * cancel mask; 0x80145AD4 is the shared text buffer this function prints the
 * row fraction into, and 0x801F294C is the shared overlay step byte. The
 * overlay's own "%d/%d" format sits at the head of its payload at 0x801D0C04. */
extern u16 GAME_FRONT_PAD_STATE; /* @source 0x80145AA8 @kind data */
extern u16 confirmPadMaskState; /* @source 0x80145AC2 @kind data */
extern u16 padCancelMaskState; /* @source 0x80145AC4 @kind data */
extern u8 D_80145AD4[]; /* @source 0x80145AD4 @kind unknown */
extern const char fractionFormat[]; /* @source 0x801D0C04 @kind data */
extern u8 overlayStepGroupState; /* @source 0x801F294C @kind data */

/* @source 0x80150098 @kind function */
extern void drawGlyphString(s16 arg0, s16 arg1, u32 arg2, const u8* arg3);

/* @source 0x801D1048 */
extern void renderRemovalQueueRows(s16 arg0, s16 arg1, u8 arg2);

/* @source 0x801D129C */
extern void renderFairySectionRows(s16 arg0, s16 arg1, u8 arg2);

/* @source 0x801D14C8 */
extern void renderPendingNotificationRows(s16 arg0, s16 arg1, u8 arg2);

/* @source 0x801D1724 */
extern void renderPanelBackgroundTiles(u16 arg0, u16 arg1);

/* @source 0x801D0D4C
 * @behavior Step 1 of this overlay's handler run at 0x801D1950, which the
 *           leading blob's step dispatcher at 0x801D0C10 indexes with the
 *           shared step byte 0x801F294C and calls with no arguments and no
 *           used result. It reads the row cursor at 0x801D19F4 and walks the
 *           three section row counts at 0x801D19F0 through 0x801D19F2,
 *           subtracting each count until the remaining cursor is below the
 *           section's row count, which selects the active section and its row.
 *           It paints the panel background through renderPanelBackgroundTiles
 *           at (0x20, 0x18), then dispatches on that section to the matching row
 *           drawer at (0x28, 0x28, row): section 0 to renderRemovalQueueRows,
 *           section 1 to renderFairySectionRows and every other section to
 *           renderPendingNotificationRows. It then formats the row counter as
 *           (cursor + 1)/total through the overlay format "%d/%d" at
 *           0x801D0C04 into the shared text buffer at 0x80145AD4 and draws it
 *           through drawGlyphString at (0xEE, 0x2C). While the shared pad-state
 *           halfword at 0x80145AA8 carries 0x2000 it advances the cursor and
 *           wraps it to 0 once it reaches the total row count; while it carries
 *           0x8000 it decrements the cursor and wraps it below zero to
 *           total - 1. When the pad state shares a bit with either the confirm
 *           mask at 0x80145AC2 or the cancel mask at 0x80145AC4 it advances the
 *           shared step byte at 0x801F294C by one. It returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCurrentListSection(void) {
    u8 section;
    u8 row;

    row = D_801D19F4;
    section = 0;
    while (1) {
        if (row < D_801D19F0[section]) {
            break;
        }
        row -= D_801D19F0[section];
        section++;
    }

    renderPanelBackgroundTiles(0x20, 0x18);
    switch (section) {
    case 0:
        renderRemovalQueueRows(0x28, 0x28, row);
        break;
    case 1:
        renderFairySectionRows(0x28, 0x28, row);
        break;
    case 2:
    default:
        renderPendingNotificationRows(0x28, 0x28, row);
        break;
    }

    row = D_801D19F0[0] + D_801D19F1 + D_801D19F2;
    if (GAME_FRONT_PAD_STATE & 0x2000) {
        D_801D19F4 = D_801D19F4 + 1;
        if ((s8)D_801D19F4 >= row) {
            D_801D19F4 = 0;
        }
    }
    if (GAME_FRONT_PAD_STATE & 0x8000) {
        D_801D19F4 = D_801D19F4 - 1;
        if ((s8)D_801D19F4 < 0) {
            D_801D19F4 = row - 1;
        }
    }

    sprintf((char *)D_80145AD4, fractionFormat, (s8)D_801D19F4 + 1, row);
    drawGlyphString(0xEE, 0x2C, 0, D_80145AD4);
    if (GAME_FRONT_PAD_STATE & (padCancelMaskState | confirmPadMaskState)) {
        overlayStepGroupState = overlayStepGroupState + 1;
    }
}
