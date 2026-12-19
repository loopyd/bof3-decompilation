#include "bof3/ui/shop00_internal.h"

/* The two record selector bytes live at +0 and +0x24 of the byte pointer in
 * notePanelModeState. The original materializes that address once and reaches the
 * second byte with a 0x24 offset instead of a folded absolute store, so the
 * pointer is a mutable byte pointer advanced by the record stride (same shape
 * as initializeShopUiState); a plain absolute access folds back into a
 * one-instruction lui $at store. */
/* @source 0x801E2724
 * @behavior initializes the two 0x24-byte shop panel records anchored at
 *           notePanelModeState: writes the leading byte 1 of both records, the fixed
 *           field runs (7, 16, 2, 320, 63) for the first record and
 *           (7, 17, 2, 180, 240) for the second, and copies the main-RAM byte
 *           selectedFieldRecordState into the first record's byte at +0x0A. The caller
 *           stepListItemOpen runs it inside
 *           the shop UI transition after the sound cues 0x103 and 0x102 and
 *           before it clears the cursor-visible flag cursorVisibleFlagState, re-arms
 *           phaseTimer with 8 and advances the UI sub-step byte D_80148652.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initShopPanelRecords(void) {
  u8* base;
  u8 snapshot;

  base = notePanelModeState;
  snapshot = selectedFieldRecordState;
  notePanelKindState = 7;
  notePanelParamState = 16;
  notePanelRunState = 2;
  notePanelXState = 320;
  notePanelYState = 63;
  selectedNoteEntryState = snapshot;
  base[0] = 1;
  noteDetailKindState = 7;
  noteDetailParamState = 17;
  bateUiState = 2;
  panelExtentXState = 180;
  panelExtentYState = 240;
  base += 0x24;
  base[0] = 1;
}
