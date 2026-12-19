#include "bof3/ui/shop00_internal.h"

/* @source 0x801D4BBC
 * @behavior shop sub-step handler at table entry 5 of the sub-step handler
 *           table valuePanelSubstepTable, which dispatchUiSubTable1 dispatches with the UI
 *           sub-step byte D_80148652 as index: emits the shop panel strip
 *           through this EMI's panel strip emitter renderPanelStrip with the fixed
 *           panel arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM
 *           CLUT-bank byte clutBank as the fifth argument, submits the
 *           texture row 0x1C at row 0x16 through drawEncodedTextAt with the value
 *           returned by resolveTextHandle(panelVariantState + 0x85) as its fifth
 *           argument, draws the sliding shop value panel through
 *           drawShopValuePanel at the origin (0x62, 0x4C) with the overlay flag byte
 *           valuePanelVariantState, the main-RAM byte D_8018E260 and the variant constant
 *           1, then clears the panel through runEachOccupiedStep with five zero
 *           arguments.
 *           When the selected action id D_8018E228 is zero it collects the
 *           save-slot list through collectSaveSlotsBlocks: while
 *           the collected entry count saveRecordCountState is nonzero it rebuilds the
 *           three panel records through rebuildPanelRecordTable, arms that
 *           count with 3, clears the selected row byte saveSlotCursorState and advances
 *           the UI sub-step byte by one; otherwise it selects the action id 5
 *           when the remaining-capacity byte saveListCapacityState is nonzero and 4 when
 *           that byte is zero. That empty-list path and the nonzero action id
 *           both play the main-exe sound cue 0x107 through the cue dispatcher
 *           queueFrontendCue and arm the UI sub-step byte with 0xC.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderShopValueSave(void) {
  u8* step;
  u8 next;

  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(panelVariantState + 0x85));
  drawShopValuePanel(0x62, 0x4C, valuePanelVariantState, D_8018E260, 1);
  runEachOccupiedStep(0, 0, 0, 0, 0);
  if (D_8018E228 == 0) {
    collectSaveSlotsBlocks();
    if (saveRecordCountState != 0) {
      rebuildPanelRecordTable();
      /* The original materialises the sub-step byte's address once, loads the
       * byte before the two arming stores and keeps the incremented value for
       * the store that fills the return jump's delay slot, so the byte is read
       * into a local at the original's load position. */
      step = &D_80148652;
      next = *step;
      saveRecordCountState = 3;
      saveSlotCursorState = 0;
      *step = next + 1;
      return;
    }
    if (saveListCapacityState != 0) {
      D_8018E228 = 5;
    } else {
      D_8018E228 = 4;
    }
  }
  queueFrontendCue(0x107);
  D_80148652 = 0xC;
}
