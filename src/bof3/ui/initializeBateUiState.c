#include "bof3/bof3.h"

extern u8 D_80144F5A[]; /* @source 0x80144F5A @kind data */
extern u8 uiWorkHeadState; /* @source 0x80148330 @kind data */
extern u8 uiWorkCursorState[]; /* @source 0x80148331 @kind data */
extern u8 uiWorkRowState; /* @source 0x80148332 @kind data */
extern u8 uiOwnerModeState; /* @source 0x80148333 @kind data */
extern s16 panelBaseXState; /* @source 0x80148334 @kind data */
extern s16 panelBaseYState; /* @source 0x80148336 @kind data */
extern u8 D_80148338; /* @source 0x80148338 @kind data */
extern u8 D_80148339; /* @source 0x80148339 @kind data */
extern u8 selectedBankIndexState; /* @source 0x8014833A @kind data */
extern u8 D_8014833B; /* @source 0x8014833B @kind data */
extern u8 D_8014833D; /* @source 0x8014833D @kind data */
extern s16 panelCodeState; /* @source 0x80148340 @kind data */
extern u8* D_80148350; /* @source 0x80148350 @kind data */
extern u8 listPanelModeState; /* @source 0x80148354 @kind data */
extern u8 listPanelKindState; /* @source 0x80148355 @kind data */
extern u8 listPanelParamState; /* @source 0x80148356 @kind data */
extern u8 listPanelStepState; /* @source 0x80148357 @kind data */
extern s16 listPanelXState; /* @source 0x80148358 @kind data */
extern s16 listPanelYState; /* @source 0x8014835A @kind data */
extern u8 listPanelColumnState; /* @source 0x8014835E @kind data */
extern u8 listPanelRowState; /* @source 0x8014835F @kind data */
extern u8 listPanelSlotState; /* @source 0x80148360 @kind data */
extern u8 selectedFieldRecordState; /* @source 0x80148361 @kind data */
extern u8* D_80148374; /* @source 0x80148374 @kind data */
extern u8 notePanelModeState; /* @source 0x80148378 @kind data */
extern u8 notePanelKindState; /* @source 0x80148379 @kind data */
extern u8 notePanelParamState; /* @source 0x8014837A @kind data */
extern u8 notePanelRunState; /* @source 0x8014837B @kind data */
extern s16 notePanelXState; /* @source 0x8014837C @kind data */
extern s16 notePanelYState; /* @source 0x8014837E @kind data */
extern s16 D_80148388; /* @source 0x80148388 @kind data */
extern s16 D_8014838A; /* @source 0x8014838A @kind data */
extern u8 D_8014839C; /* @source 0x8014839C @kind data */
extern u8 noteDetailKindState; /* @source 0x8014839D @kind data */
extern u8 noteDetailParamState; /* @source 0x8014839E @kind data */
extern u8 bateUiState; /* @source 0x8014839F @kind data */
extern s16 panelExtentXState; /* @source 0x801483A0 @kind data */
extern s16 panelExtentYState; /* @source 0x801483A2 @kind data */
extern s16 D_801483AC; /* @source 0x801483AC @kind data */
extern s16 D_801483AE; /* @source 0x801483AE @kind data */
extern u8 noteCursorArmState; /* @source 0x801483C0 @kind data */
extern u8 D_801483C1; /* @source 0x801483C1 @kind data */
extern u8 noteCursorLimitState; /* @source 0x801483C2 @kind data */
extern u8 D_801D8EE0[]; /* @source 0x801D8EE0 @kind data */

/* @source 0x801D1C90
 * @behavior Initializes the shared BATE (masters) UI work block: the head state
 *           bytes uiWorkHeadState..uiOwnerModeState and the halfword pairs
 *           panelBaseXState/panelBaseYState, the three panel records anchored at
 *           listPanelModeState, notePanelModeState and D_8014839C, the cursor block
 *           D_80148338..panelCodeState, and the record pointer D_801D8EE0
 *           published at D_80148350 and D_80148374. While scanning the first
 *           three shared party ids D_80144F5A it publishes the index of the
 *           first id that is zero or seven through the cell eleven bytes past
 *           uiWorkCursorState (D_8014833C) and leaves that cell unchanged when no id
 *           matches.
 * @status partial
 * @match 77.17
 * @residual 98/127 insns at the original 508-byte size. The loop uses the
 *           original cursor and sentinel registers, but the sentinel load
 *           follows the cursor setup rather than preceding the base setup.
 *           Tail constant scheduling and allocation still differ, including
 *           the two -0x14 halfword stores moving ahead of the zero stores.
 */
void initializeBateUiState(void) {
  u8* base;
  u8* slot;
  u8 index;

  index = 0;
  base = uiWorkCursorState;
  slot = base + 11;
  base[0] = 2;
  uiWorkRowState = 2;
  uiOwnerModeState = 2;
  uiWorkHeadState = 1;
  panelBaseXState = 0x140;
  panelBaseYState = 0x3E;
  for (; index < 3; index++) {
    if (D_80144F5A[index] == 0 || D_80144F5A[index] == 7) {
      slot[0] = index;
      break;
    }
  }
  listPanelXState = -0xAA;
  listPanelYState = 0x3E;
  listPanelSlotState = 7;
  listPanelRowState = 0xFF;
  slot = D_801D8EE0;
  D_80148350 = slot;
  D_80148374 = slot;
  notePanelXState = 0x14;
  D_8014838A = 0x118;
  panelExtentXState = 0xA4;
  D_80148339 = 0;
  D_8014833B = 0;
  selectedBankIndexState = 0;
  D_80148338 = 0;
  D_8014833D = 0;
  panelCodeState = 0;
  listPanelKindState = 2;
  listPanelParamState = 3;
  listPanelStepState = 2;
  listPanelModeState = 1;
  listPanelColumnState = 0;
  selectedFieldRecordState = 1;
  notePanelKindState = 2;
  notePanelParamState = 4;
  notePanelRunState = 2;
  notePanelModeState = 1;
  notePanelYState = -0x14;
  D_80148388 = 0;
  noteDetailKindState = 2;
  noteDetailParamState = 4;
  bateUiState = 3;
  D_8014839C = 1;
  panelExtentYState = -0x14;
  D_801483AC = 0;
  D_801483AE = 0x80;
  D_801483C1 = 2;
  noteCursorLimitState = 1;
  noteCursorArmState = 0;
}
