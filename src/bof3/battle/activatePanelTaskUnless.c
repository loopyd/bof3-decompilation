#include "bof3/battle/battle03_internal.h"

/* @source 0x801E9F18
 * @behavior Second of the three panel-task root handlers dispatched by panel
 * byte +0x03 through the table copied off 0x801D0FE0 (syncPanelHandFields). It
 * returns while the battle selection gate byte 0x801462EF is clear. With the
 * gate set it takes panel byte +0x0A as a battler index and returns only when
 * checkBattlerInactiveFlag4000 reports that battler inactive while both
 * selection setup predicates report disabled; otherwise it activates the panel
 * task for the queued selection slot whose first byte activeSelectionSlotState equals panel
 * byte +0x0A and again when that slot byte carries bit 0x80.
 * @status exact
 * @match 100.00
 * @residual none
 */
void activatePanelTaskUnless(void) {
  if (battleSelectionGate == 0) {
    return;
  }
  if (checkBattlerInactiveFlag4000(((u8*)battlePanelRoot)[0xA]) != 0 &&
      selectionSetupEnabled() == 0 && selectionSetupEnabledB() == 0) {
    return;
  }
  if (*activeSelectionSlotState == ((u8*)battlePanelRoot)[0xA]) {
    activatePanelTask();
  }
  if ((*activeSelectionSlotState & 0x80) != 0) {
    activatePanelTask();
  }
}
