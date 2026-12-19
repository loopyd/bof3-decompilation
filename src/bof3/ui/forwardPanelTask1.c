#include "bof3/ui/shop00_internal.h"

/* @source 0x801E36F8
 * @behavior forwards the global panel task root (panelTaskRoot, 0x80148648) to the
 *           shop panel helper drawShopItemDetail as its argument; the call's result
 *           is unused and the wrapper returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void forwardPanelTask1(void) {
  drawShopItemDetail(panelTaskRoot);
}
