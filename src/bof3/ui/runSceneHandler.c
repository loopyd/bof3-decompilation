#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801C1E3C
 * @behavior Dispatches the indexed handler for the current scenario.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSceneHandler(u8 index)
{
  scenarioRunHandlerTable[scenarioState.scenario_id][index]();
}
