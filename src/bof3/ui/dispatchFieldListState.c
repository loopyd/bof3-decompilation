#include "bof3/ui/shop00_internal.h"

/* @source 0x801E3E4C
 * @behavior panel state dispatcher sibling of dispatchPriceListState, dispatchPanelState1,
 *           dispatchPanelState2, dispatchPanelState3 and func_801E4224: calls the handler
 *           partyMemberStateTable[shopPanelRoot->state] selected by the panel task root state
 *           byte with no arguments (framed jalr), then forwards the same panel
 *           task root to the shop field-list emitter renderPartyMemberBox with its x
 *           and field-6 halfwords (lhu), its byte 0xA (lbu) and the constants
 *           0 and 0, the last one on the stack.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchFieldListState(void) {
  partyMemberStateTable[shopPanelRoot->state]();
  renderPartyMemberBox(shopPanelRoot->x, shopPanelRoot->field_06,
                *((u8*)((u8*)shopPanelRoot) + 0xA), 0, 0);
}
