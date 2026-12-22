#include "bof3/bof3.h"

/* Overlay-local panel step byte: it sits in the zero word immediately after
 * this overlay's handler run at 0x801D1750 and counts 0 through 4. */
extern u8 D_801D1774; /* @source 0x801D1774 @kind data */

/* CLUT bank byte the backdrop painter takes as its trailing argument. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Head mode/cursor byte of the shared UI work block; the commu work-block
 * initialiser 0x801D16A4 arms it to 2. */
extern u8 uiOwnerModeState; /* @source 0x80148333 @kind data */

/* Shared frontend mode byte the commit path latches. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Overlay step byte the enclosing handler run advances once its request
 * completes. */
extern u8 D_801F294D; /* @source 0x801F294D @kind data */

/* Fairy slot index byte; it selects one stride-8 record of the shared
 * 0x801455C8 active-record table. */
extern u8 fairySlotIndexState; /* @source 0x801448ED @kind data */

/* Byte views of the selected record: its kind byte at +2 and its state byte at
 * +3, whose low nibble selects the per-kind flag table. */
extern u8 fairyRecordStateTable[]; /* @source 0x801455CA @kind data */
extern u8 D_801455CB[]; /* @source 0x801455CB @kind data */

/* The four per-kind flag tables the low nibble of the record state byte
 * selects; the record kind byte indexes the selected table. */
extern u8 D_801C8970[]; /* @source 0x801C8970 @kind table */
extern u8 D_801C90E9[]; /* @source 0x801C90E9 @kind table */
extern u8 D_801C98B1[]; /* @source 0x801C98B1 @kind table */
extern u8 D_801C9E89[]; /* @source 0x801C9E89 @kind table */

/* Shared twelve-byte item-name buffer and the terminator byte cleared directly
 * after it. */
extern u8 itemNameStrings[]; /* @source 0x801490D8 @kind data */
extern u8 itemNameTerminator[]; /* @source 0x801490E4 @kind data */

/* Shaded backdrop rectangle painter: x, y, width, height, shade and the CLUT
 * bank byte. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Inset rectangle painter used for the framed area inside a backdrop. */
extern void func_801AED54(s32 x, s32 y, s32 width, s32 height,
                          s32 arg4); /* @source 0x801AED54 */

/* Shared front-end frame/update slice. */
extern void func_80158E50(void); /* @source 0x80158E50 */

/* Shared action/entry starter taking an action id. */
extern void startFrontendAction(s32 action_id); /* @source 0x80150224 @kind function */

/* Local item-name helper of the shared EXE image: it answers the pointer to the
 * name selected by the record state byte and its kind byte. */
extern u8* getEquipRecordBase(s32 arg0, u8 arg1); /* @source 0x80165D48 @kind function */

/* @source 0x801D12C8
 * @behavior Advances the overlay panel step byte at 0x801D1774 while it is
 *           below 4, then paints one framed panel at that step through
 *           drawFramedTexturedPanel, 0x118 by 0x13 at x 0x14 with shade 0xF2 and the
 *           CLUT bank byte at 0x80144952, and func_801AED54, 0x113 by 0xF at
 *           x 0x16, both at y 0x12 minus twelve times the step, narrowed to the
 *           backdrop painter's 16-bit coordinate and taken unmodified by the
 *           32-bit inset call.
 *           While the shared UI work block head byte at 0x80148333 reads
 *           nonzero it returns. Otherwise it begins one shared front-end
 *           frame/update slice through func_80158E50 and resolves the stride-8
 *           active-record selected by the fairy slot index byte at 0x801448ED:
 *           the low nibble of that record's state byte at 0x801455CB selects one
 *           of the four per-kind flag tables at 0x801C8970, 0x801C90E9,
 *           0x801C98B1 and 0x801C9E89, indexed by the record's kind byte at
 *           0x801455CA with strides 18, 24, 22 and 20. When bit 3 of that
 *           entry is set it starts action 0xEB through startFrontendAction and sets
 *           the overlay step byte at 0x801F294D to 6. Otherwise it resolves the
 *           record's twelve-byte item name through getEquipRecordBase from the state
 *           byte and the kind byte, copies it into the shared buffer at
 *           0x801490D8, clears the terminator byte at 0x801490E4, starts action
 *           0x61 through startFrontendAction, resets the panel step byte at
 *           0x801D1774 to zero and advances the overlay step byte at 0x801F294D
 *           by one. Every completed path latches the shared frontend mode byte
 *           at 0x80143BB0 to 2 without returning a value. It takes no arguments
 *           and its only in-image reference is the handler-table word at
 *           0x801D1768, reached as entry 4 of the run based at 0x801D1758 that
 *           the overlay's step dispatcher 0x801D0C5C indexes with the byte at
 *           0x801F294D and calls with no arguments and no used result, so it
 *           has no jal caller.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderSlidingFairyAction(void) {
    u8 step;
    u8 flag;
    u8 *name;
    s32 i;

    if (D_801D1774 < 4) {
        D_801D1774 = D_801D1774 + 1;
    }
    drawFramedTexturedPanel(0x14, 0x12 - D_801D1774 * 12, 0x118, 0x13, 0xF2,
                  clutBank);
    func_801AED54(0x16, 0x14 - D_801D1774 * 12, 0x113, 0xF, 0);
    if (uiOwnerModeState != 0) {
        return;
    }
    func_80158E50();
    switch (D_801455CB[fairySlotIndexState * 8] & 0xF) {
    case 0:
        flag = D_801C8970[fairyRecordStateTable[fairySlotIndexState * 8] * 18];
        flag &= 8;
        break;
    case 1:
        flag = D_801C90E9[fairyRecordStateTable[fairySlotIndexState * 8] * 24];
        flag &= 8;
        break;
    case 2:
        flag = D_801C98B1[fairyRecordStateTable[fairySlotIndexState * 8] * 22];
        flag &= 8;
        break;
    default:
        flag = D_801C9E89[fairyRecordStateTable[fairySlotIndexState * 8] * 20];
        flag &= 8;
        break;
    }
    if (flag != 0) {
        startFrontendAction(0xEB);
        step = 6;
    } else {
        name = getEquipRecordBase(D_801455CB[fairySlotIndexState * 8],
                             fairyRecordStateTable[fairySlotIndexState * 8]);
        for (i = 0; i < 12; i++) {
            itemNameStrings[i] = name[i];
        }
        itemNameTerminator[0] = 0;
        startFrontendAction(0x61);
        step = D_801F294D;
        D_801D1774 = 0;
        step = step + 1;
    }
    D_801F294D = step;
    D_80143BB0 = 2;
}
