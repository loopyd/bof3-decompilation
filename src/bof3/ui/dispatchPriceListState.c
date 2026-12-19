#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2EB0
 * @behavior panel state dispatcher: calls the handler selected by the panel
 *           task root's state byte (priceListStateTable[shopPanelRoot->state]) with no
 *           arguments (framed jalr), then steps the same panel task root
 *           through drawShopPriceList.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPriceListState(void) {
  priceListStateTable[shopPanelRoot->state]();
  drawShopPriceList(shopPanelRoot);
}
