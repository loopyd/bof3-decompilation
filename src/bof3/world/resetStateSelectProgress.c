#include "bof3/world/area02613_internal.h"

/**
 * @source 0x801F305C
 * @behavior Resets the area state and selects scenario progress from the area flags.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetStateSelectProgress(void) {
  s32 flags;

  flags = areaMode;
  areaStatusCode = 0xFFFF;
  switch (flags) {
  case 0:
    g_ScenarioProgress = 8;
    break;
  case 1:
    g_ScenarioProgress = 15;
    break;
  }
}
