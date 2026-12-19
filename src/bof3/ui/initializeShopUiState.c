#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2650
 * @behavior initializes shop UI state fields.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeShopUiState(void) {
  u8* base;

  base = uiWorkHeadState;
  uiWorkCursorState = 7;
  uiWorkRowState = 0;
  uiOwnerModeState = 2;
  base[0] = 1;
  base += 0x2F4;
  panelBaseXState = 20;
  panelBaseYState = -20;
  panelColumnCountState = 3;
  panelCodeState = 0;
  panelRowCountState = 7;
  base[0] = 0;
  listPanelParamState = 15;
  listPanelSlotState = 0x7F;
  listPanelXState = -100;
  listPanelKindState = 7;
  listPanelStepState = 2;
  listPanelRowState = 0;
  listPanelColumnState = 0;
  selectedFieldRecordState = 0;
  listPanelScrollState = 0;
  listPanelYState = 62;
  base -= 0x2D0;
  *base = 1;
}
