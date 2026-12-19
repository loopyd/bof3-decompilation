#include "bof3/ui/game00_internal.h"

/* @source 0x801996A8
 * @behavior front-end panel state dispatcher: calls the handler selected by the
 * panel task root state byte (panelUpdateHandlerTable[gamePanelRoot->state]) with no arguments
 * (framed jalr), then runs the panel task update over the same task root
 * through func_801D7AD0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callPanelStateHandler2(void) {
  panelUpdateHandlerTable[gamePanelRoot->state]();
  func_801D7AD0(gamePanelRoot);
}
