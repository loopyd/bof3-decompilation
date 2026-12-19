#include "bof3/battle/battle15_internal.h"

/* @source 0x80099114
 * @behavior queues event 0x106, stages the active message slot, and resets
 * the battle selection state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueEventNoStore(void) {
  queueFrontendCue(0x106u);
  submitSlotScriptEvent((s32)BATTLE_ACTIVE_MESSAGE_SLOT_PTR);
  D_801462E1 = 4u;
  battleDispatchStep = 2u;
  battleSelectionGate = 0u;
  D_801462E3 = 0u;
  D_801462E4 = 1u;
}
