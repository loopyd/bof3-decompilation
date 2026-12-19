#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2DB4
 * @behavior panel state dispatcher sibling of dispatchCommandRowState and
 *           dispatchMoneyPanelState: calls the handler selected by the panel task root
 *           state byte (equipPanelStateTable[shopPanelRoot->state]) with no arguments
 *           (framed jalr), then draws the shop panel through
 *           drawShopEquipPanel with the same task root's x and field-6
 *           halfwords and the main-RAM byte fieldRecordIndexTable[D_80144F5A[task byte
 *           0xA]].
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEquipPanelState(void) {
  equipPanelStateTable[shopPanelRoot->state]();
  drawShopEquipPanel(shopPanelRoot->x, shopPanelRoot->field_06,
                     fieldRecordIndexTable[D_80144F5A[*((u8*)((u8*)shopPanelRoot) + 0xA)]]);
}
