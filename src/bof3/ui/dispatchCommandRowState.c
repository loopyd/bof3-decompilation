#include "bof3/ui/shop00_internal.h"

/* @source 0x801E29C8
 * @behavior panel state dispatcher sibling of dispatchMoneyPanelState, dispatchPriceListState,
 *           dispatchPanelState1 and dispatchInkPanelState: calls the handler selected by the
 *           panel task root state byte (commandRowStateTable[shopPanelRoot->state]) with no
 *           arguments (framed jalr), then draws the shop command row through
 *           drawShopCommandRow with the same task root's x and field-6
 *           halfwords, its bytes 0xA and 0xB and the constant 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchCommandRowState(void) {
  commandRowStateTable[shopPanelRoot->state]();
  drawShopCommandRow(shopPanelRoot->x, shopPanelRoot->field_06,
                    *((u8*)((u8*)shopPanelRoot) + 0xA), *((u8*)((u8*)shopPanelRoot) + 0xB), 0);
}
