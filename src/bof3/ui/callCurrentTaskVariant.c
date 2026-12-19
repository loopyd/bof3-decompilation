#include "bof3/ui/commu00_internal.h"

/* @behavior Copies the current task pointer into the scratch work slot, copies
 * its variant-state byte to its resource-id byte, then dispatches that ID.
 * @source 0x801F1638
 * @status exact
 * @match 100.00
 * @residual none
 */
void callCurrentTaskVariant(void) {
  Commu00TaskSlot *task;

  task = currentTask;
  commu00ScratchTask = task;
  task->resource_id = task->variant_state;
  selectRouteResource(commu00ScratchTask->resource_id);
}
