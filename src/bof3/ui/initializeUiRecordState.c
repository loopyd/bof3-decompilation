#include "bof3/bof3.h"

extern u8 uiWorkHeadState; /* @source 0x80148330 @kind data */
extern u8 uiWorkCursorState; /* @source 0x80148331 @kind data */
extern u8 uiWorkRowState; /* @source 0x80148332 @kind data */
extern u8 uiOwnerModeState; /* @source 0x80148333 @kind data */
extern s16 panelBaseXState; /* @source 0x80148334 @kind data */
extern s16 panelBaseYState; /* @source 0x80148336 @kind data */
extern u8 listPanelModeState; /* @source 0x80148354 @kind data */
extern u8 listPanelKindState; /* @source 0x80148355 @kind data */
extern u8 listPanelParamState; /* @source 0x80148356 @kind data */
extern u8 listPanelStepState; /* @source 0x80148357 @kind data */
extern s16 listPanelXState; /* @source 0x80148358 @kind data */
extern s16 listPanelYState; /* @source 0x8014835A @kind data */
extern u8 notePanelModeState; /* @source 0x80148378 @kind data */
extern u8 notePanelKindState; /* @source 0x80148379 @kind data */
extern u8 notePanelParamState; /* @source 0x8014837A @kind data */
extern u8 notePanelRunState; /* @source 0x8014837B @kind data */
extern s16 notePanelXState; /* @source 0x8014837C @kind data */
extern s16 notePanelYState; /* @source 0x8014837E @kind data */
extern u8 selectedNoteEntryState; /* @source 0x80148382 @kind data */
extern u8 D_80148383; /* @source 0x80148383 @kind data */
extern u8 D_8014839C; /* @source 0x8014839C @kind data */
extern u8 noteDetailKindState; /* @source 0x8014839D @kind data */
extern u8 noteDetailParamState; /* @source 0x8014839E @kind data */
extern u8 bateUiState; /* @source 0x8014839F @kind data */
extern s16 panelExtentXState; /* @source 0x801483A0 @kind data */
extern s16 panelExtentYState; /* @source 0x801483A2 @kind data */
extern u8 D_801483A6; /* @source 0x801483A6 @kind data */
extern u8* D_801483BC; /* @source 0x801483BC @kind data */
extern u8 D_801DA028[]; /* @source 0x801DA028 @kind data */

/* @source 0x801D1D1C
 * @behavior Initializes the SHISU (masters) system-mode work state: the two
 *           panel origin/offset halfword pairs listPanelXState/listPanelYState and
 *           notePanelXState/notePanelYState, the panel extent halfwords
 *           panelExtentXState/panelExtentYState, the per-panel mode bytes at listPanelModeState,
 *           notePanelModeState and D_8014839C, and the remaining cursor/mask bytes of
 *           the shared UI work block, then publishes the four-byte handle table
 *           D_801DA028 as the block's record pointer D_801483BC. The offset and
 *           mask bytes are written through one reused s16 local, which is the
 *           form that gives both literals the original's a1 register.
 * @status partial
 * @match 91.43
 * @residual One contiguous six-instruction block is scheduled at the block head
 *           instead of in source position: the s16 local's -100 definition plus
 *           the listPanelYState/notePanelYState stores and its 0xFF redefinition occupy
 *           offsets 0x00-0x14, while the original places the -100 definition at
 *           0x0C, the two stores at 0x28/0x34 and the 0xFF definition at 0x38.
 *           The local's definition and its dependent stores schedule as one
 *           chain whenever they come from one quantity; spelling the same
 *           literals inline keeps them in place but then the allocator uses v0
 *           for both and the 0x80148383/0x801483A6 stores pull up with their
 *           definition, which measured 60/70.
 */
void initializeUiRecordState(void)
{
    s16 value;

    uiWorkHeadState = 0;
    uiWorkCursorState = 1;
    uiWorkRowState = 0;
    uiOwnerModeState = 2;
    panelBaseXState = 0;
    panelBaseYState = 0;
    listPanelXState = 0x14;
    notePanelXState = 0x70;
    value = -100;
    listPanelYState = value;
    notePanelYState = value;
    value = 0xFF;
    selectedNoteEntryState = 8;
    noteDetailParamState = 3;
    panelExtentXState = -0x78;
    panelExtentYState = 0x3F;
    listPanelModeState = 1;
    listPanelKindState = 1;
    listPanelParamState = 1;
    listPanelStepState = 2;
    notePanelModeState = 1;
    notePanelKindState = 1;
    notePanelParamState = 2;
    notePanelRunState = 2;
    D_80148383 = value;
    D_8014839C = 1;
    noteDetailKindState = 1;
    bateUiState = 2;
    D_801483A6 = value;
    D_801483BC = D_801DA028;
}
