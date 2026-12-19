#include "bof3/ui/shop00_internal.h"

/* @source 0x801E3720
 * @behavior panel state dispatcher sibling of dispatchPriceListState: calls the handler
 *           equipCategoryStateTable[shopPanelRoot->state] selected by the panel task root's
 *           state byte with no arguments (framed jalr), then forwards the same
 *           panel task root to the shop panel step renderEquipCategoryAvailability. The three
 *           pointer entries present in the shipped payload are noopHandler
 *           (0x801E2800), advancePanelXClamp2 and retreatPanelXTo75.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPanelState1(void) {
  equipCategoryStateTable[shopPanelRoot->state]();
  renderEquipCategoryAvailability(shopPanelRoot);
}
