#include "bof3/ui/shop00_internal.h"

/* @source 0x801E4338
 * @behavior panel state dispatcher sibling of dispatchPriceListState, dispatchPanelState1,
 *           dispatchPanelState2, dispatchPanelState3 and dispatchListBuildState: calls the handler
 *           selected by the panel task root state byte
 *           (texturePanelStateTable[shopPanelRoot->state]) with no arguments (framed jalr),
 *           then forwards the same panel task root to the shop panel emitter
 *           func_801E4DF4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPanelFrameState(void) {
  texturePanelStateTable[shopPanelRoot->state]();
  func_801E4DF4(shopPanelRoot);
}
