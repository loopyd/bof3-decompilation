#include "bof3/ui/shop00_internal.h"

/* @source 0x801E440C
 * @behavior panel state dispatcher sibling of dispatchPriceListState, dispatchPanelState1,
 *           dispatchPanelState2, dispatchPanelState3, dispatchListBuildState and dispatchPanelFrameState:
 *           calls the handler selected by the panel task root state byte
 *           (fieldGridStateTable[shopPanelRoot->state]) with no arguments (framed jalr),
 *           then forwards the same panel task root to the shop panel emitter
 *           func_801E4E9C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchFieldIconState(void) {
  fieldGridStateTable[shopPanelRoot->state]();
  func_801E4E9C(shopPanelRoot);
}
