#include "bof3/battle/battle03_internal.h"

/* @behavior dispatches one of three locally owned battle handlers by state byte +0x03.
 * Table words at 0x801D0FA0 are 0x801E915C, 0x801E91CC, and 0x801EAB64.
 * @source 0x801E90FC
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchPanelClamp(void) {
  Battle03DispatchTable handlers;

  handlers = panelClampHandlersTable;
  handlers.handlers[((u8*)battlePanelRoot)[3]]();
}
