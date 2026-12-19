#include "bof3/ui/shop00_internal.h"

/* @source 0x801E4224
 * @behavior panel state dispatcher sibling of dispatchPriceListState, dispatchPanelState1,
 *           dispatchPanelState2 and dispatchPanelState3: calls the handler selected by the
 *           panel task root's state byte (listBuildStateTable[shopPanelRoot->state]) with
 *           no arguments (framed jalr), then forwards the same panel task root
 *           to the shop panel step func_801E45C0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchListBuildState(void) {
  listBuildStateTable[shopPanelRoot->state]();
  func_801E45C0(shopPanelRoot);
}
