#include "bof3/ui/shop00_internal.h"

/* @source 0x801E3CF8
 * @behavior panel state dispatcher sibling of dispatchPriceListState, dispatchPanelState1 and
 *           dispatchPanelState2: calls the handler fieldSkillStateTable[shopPanelRoot->state]
 *           selected by the panel task root state byte with no arguments
 *           (framed jalr), then forwards the same panel task root to the shop
 *           panel step renderFieldSkillPanel.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPanelState3(void) {
  fieldSkillStateTable[shopPanelRoot->state]();
  renderFieldSkillPanel(shopPanelRoot);
}
