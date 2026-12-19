#include "bof3/world/area02613_internal.h"

/**
 * @source 0x801F300C
 * @behavior Selects a table value and scenario progress from the signed area mode.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectModeTableProgress(void) {
  s32 mode;

  mode = areaMode;
  areaStatusCode = callWorkStepTable5[mode];
  switch (mode) {
  case 0:
    g_ScenarioProgress = 0xBE;
    break;
  case 1:
    g_ScenarioProgress = 0xBF;
    break;
  }
}
