#include "bof3/world/area03004_internal.h"

/* @behavior While selectionMode is zero, call func_8015D4F8(0, 0, 0x14, 0x10), request cue
 * 0x102, increment panelPhaseState, clear work byte 6 and advance work handler byte
 * 3.
 * @source 0x801DC888
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStartSelectionFx(void) {
  if (selectionMode == 0) {
    func_8015D4F8(0, 0, 0x14, 0x10);
    queueFrontendCue(0x102);
    panelPhaseState++;
    scratchpadWorkPointer[6] = 0;
    scratchpadWorkPointer[3]++;
  }
}
