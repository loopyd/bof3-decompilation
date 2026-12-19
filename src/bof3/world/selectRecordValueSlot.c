#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801DB04C
 * @behavior Selects a signed record value and records which slot was used.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectRecordValueSlot(void) {
  if (scratchpadWorkPointer[9] != 0) {
    selectedValueState = 2;
    transitionStatusState = setupFrontScriptHooks[7];
  } else {
    selectedValueState = 1;
    transitionStatusState = setupFrontScriptHooks[4];
  }
}
