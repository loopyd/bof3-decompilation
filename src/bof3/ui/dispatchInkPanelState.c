#include "bof3/ui/shop00_internal.h"

/* @source 0x801E44E0
 * @behavior panel state dispatcher sibling of dispatchPriceListState, dispatchPanelState1,
 *           dispatchPanelState2, dispatchPanelState3, dispatchListBuildState, dispatchPanelFrameState and
 *           dispatchFieldIconState: calls the handler selected by the panel task root
 *           state byte (inkPanelStateTable[shopPanelRoot->state]) with no arguments
 *           (framed jalr), then draws the shop ink panel at the same task
 *           root's x and field-6 halfwords through drawShopInkPanel, reading
 *           both fields as signed halfwords so they reach the drawer with `lh`.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchInkPanelState(void) {
  inkPanelStateTable[shopPanelRoot->state]();
  drawShopInkPanel((s16)shopPanelRoot->x, (s16)shopPanelRoot->field_06);
}
