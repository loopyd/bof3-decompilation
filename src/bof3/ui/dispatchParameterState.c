#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2C18
 * @behavior panel state dispatcher sibling of func_801E2DB4: calls the handler
 *           selected by the panel task root state byte
 *           (parameterPanelStateTable[shopPanelRoot->state]) with no arguments (framed jalr),
 *           then forwards the same task root's x and field-6 halfwords, the
 *           field-record index fieldRecordIndexTable[D_80144F5A[task byte 0xA]], task byte
 *           0xB and task byte 0xC to the shop parameter panel
 *           drawShopParameterPanel.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchParameterState(void) {
  parameterPanelStateTable[shopPanelRoot->state]();
  drawShopParameterPanel(shopPanelRoot->x, shopPanelRoot->field_06,
                         fieldRecordIndexTable[D_80144F5A[*((u8*)((u8*)shopPanelRoot) + 0xA)]],
                         *((u8*)((u8*)shopPanelRoot) + 0xB), *((u8*)((u8*)shopPanelRoot) + 0xC));
}
