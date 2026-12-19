#include "bof3/ui/game00_internal.h"

/* @source 0x801995A4
 * @behavior front-end panel state dispatcher: calls the handler selected by the
 * panel task root state byte (panelStateHandlerTable[gamePanelRoot->state]) with no arguments
 * (framed jalr), then runs the panel task update over the same task root
 * through func_801999F8.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callPanelStateHandler(void) {
  panelStateHandlerTable[gamePanelRoot->state]();
  func_801999F8(gamePanelRoot);
}
