#include "bof3/battle/battle15_internal.h"

/* @source 0x80096E90
 * @behavior queues event 0x106, stages the active message slot, and resets
 * the battle selection state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueEvent106ResetState(void) {
  queueFrontendCue(0x106u);
  bateUiState = 1u;
  notePanelRunState = 1u;
  submitSlotScriptEvent((s32)BATTLE_ACTIVE_MESSAGE_SLOT_PTR); /* @source 0x801DEA64 @kind data */
  battleSelectionGate = 0u;
  D_801462E1 = 2u;
  battleDispatchStep = 0u;
  D_801462E3 = 0u;
  D_801462E4 = 0u;
}
