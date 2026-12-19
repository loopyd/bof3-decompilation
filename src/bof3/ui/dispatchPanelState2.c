#include "bof3/ui/shop00_internal.h"

/* @source 0x801E3BA4
 * @behavior panel state dispatcher sibling of dispatchPriceListState and dispatchPanelState1:
 *           calls the handler selected by the panel task root's state byte
 *           (noteListStateTable[shopPanelRoot->state]) with no arguments (framed jalr),
 *           then forwards the same panel task root to the shop panel step
 *           renderNoteListPanel.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPanelState2(void) {
  noteListStateTable[shopPanelRoot->state]();
  renderNoteListPanel(shopPanelRoot);
}
