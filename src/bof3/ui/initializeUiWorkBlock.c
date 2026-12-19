#include "bof3/bof3.h"

extern u8 uiWorkCursorState; /* @source 0x80148331 @kind data */
extern u8 uiWorkRowState; /* @source 0x80148332 @kind data */
extern u8 uiOwnerModeState; /* @source 0x80148333 @kind data */
extern u8 uiWorkHeadState; /* @source 0x80148330 @kind data */
extern s16 panelBaseXState; /* @source 0x80148334 @kind data */
extern s16 panelBaseYState; /* @source 0x80148336 @kind data */
extern u8 selectedBankIndexState; /* @source 0x8014833A @kind data */
extern u8 D_8014833B; /* @source 0x8014833B @kind data */
extern u8 D_8014833C; /* @source 0x8014833C @kind data */
extern u8 D_8014833D; /* @source 0x8014833D @kind data */
extern u8 D_80148338; /* @source 0x80148338 @kind data */
extern u8 D_80148339; /* @source 0x80148339 @kind data */
extern s16 panelCodeState; /* @source 0x80148340 @kind data */
extern s16 D_80148342; /* @source 0x80148342 @kind data */
extern u8 listPanelKindState; /* @source 0x80148355 @kind data */
extern u8 listPanelParamState; /* @source 0x80148356 @kind data */
extern u8 listPanelStepState; /* @source 0x80148357 @kind data */
extern u8 listPanelModeState; /* @source 0x80148354 @kind data */

/* @source 0x801D16A4
 * @behavior Initializes the commu overlay's share of the shared UI work block:
 *           the mode/cursor bytes uiWorkHeadState through uiOwnerModeState, the panel
 *           origin halfwords panelBaseXState/panelBaseYState, the mask bytes D_80148338
 *           through D_8014833D, the extent halfwords panelCodeState/D_80148342 and
 *           the trailing bytes listPanelModeState through listPanelStepState. It reads nothing
 *           and returns void through a bare `jr $ra`. The step handler
 *           0x801D0CF4 is its only reference, calling it on the screen-entry
 *           path just before arming D_801D1774 and advancing the step byte
 *           D_801F294D; 0x801D16A4 is absent from the overlay's handler table
 *           at 0x801D1750. The two repeated literals 2 and 1 stay in $v1/$a0
 *           across the whole body because they are written to both ends of the
 *           block, and the two halfword stores schedule ahead of the leading
 *           byte stores, so the byte stores are spelled first in source.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeUiWorkBlock(void)
{
    uiWorkCursorState = 2;
    uiWorkRowState = 0;
    uiOwnerModeState = 2;
    uiWorkHeadState = 1;
    panelBaseXState = -0xAA;
    panelBaseYState = 0x3E;
    selectedBankIndexState = 0;
    D_8014833B = 0;
    D_8014833C = 0;
    D_8014833D = 0xFF;
    D_80148338 = 0;
    D_80148339 = 0;
    panelCodeState = 0;
    D_80148342 = 0;
    listPanelKindState = 2;
    listPanelParamState = 1;
    listPanelStepState = 0;
    listPanelModeState = 0;
}
