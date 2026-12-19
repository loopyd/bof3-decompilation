#include "bof3/world/area00813_internal.h"

/* @source 0x801F42D4
 * @behavior selects a halfword from the local mode table, stores it to the
 * shared area value, and maps modes zero and one to scenario flags one and
 * zero respectively.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePublishModeProgress(void) {
  s32 mode;

  mode = areaMode;
  areaStatusCode = renderRadialCellsArgument[mode];
  switch (mode) {
  case 0:
    g_ScenarioProgress = 1;
    break;
  case 1:
    g_ScenarioProgress = 0;
    break;
  default:
    break;
  }
}
