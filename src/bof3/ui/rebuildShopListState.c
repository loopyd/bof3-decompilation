#include "bof3/ui/shop00_internal.h"

/* @source 0x801E0F78
 * @behavior Rebuilds the shop list/state: clears the counter byte fieldIndexCountState
 *           and refills the eight slots of the overlay list shopFieldIndexTable with
 *           the indices of the 0xA4-byte field records at fieldRecordFlagTable whose low
 *           bit is set, then resets the shop cursor, row, mode and panel state.
 *           When the byte result of
 *           querySharedSelector(0xF) is zero, it also resets the state block at
 *           backupPanelFlagState..0x8014840E. Called by the phase advance handler
 *           rebuildListPhaseStep with no arguments.
 * @status exact
 * @match 100.00
 * @residual none
 */
void rebuildShopListState(void) {
  u8* base;
  u8  i;
  u32 offset;

  fieldIndexCountState = 0;
  for (i = 0; i < 8; i++) {
    offset = i * 0xA4;
    if ((fieldRecordFlagTable[offset] & 1) != 0) {
      shopFieldIndexTable[fieldIndexCountState++] = i;
    }
  }
  base = &uiWorkCursorState;
  base[0] = 7;
  uiWorkRowState = 0;
  uiOwnerModeState = 2;
  base -= 1;
  base[0] = 1;
  panelBaseXState = 0x14;
  panelBaseYState = -0x14;
  selectedBankIndexState = 0;
  listPanelKindState = 7;
  listPanelParamState = 2;
  listPanelStepState = 2;
  listPanelModeState = 1;
  listPanelColumnState = 4;
  listPanelRowState = 0xFF;
  listPanelXState = 0x70;
  panelRowCountState = 7;
  panelColumnCountState = 3;
  listPanelYState = -0x14;
  menuRaisedFlagState = 4;
  cursorVisibleFlagState = 0;
  if ((u8)querySharedSelector(0xF) == 0) {
    backupRowOffsetState = 0x12;
    backupRowCountState = 7;
    backupPanelXState = 0x140;
    backupPanelModeState = 2;
    backupPanelFlagState = 1;
    backupPanelYState = 0x26;
  }
}
