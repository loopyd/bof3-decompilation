#include "bof3/ui/game00_internal.h"

/* @source 0x801C1DF0
 * @behavior dispatches the indexed handler for the active scenario
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSceneHandler(u8 index) {
  scenarioSceneHandlerTable[scenarioState.scenario_id][index]();
}
