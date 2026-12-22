#include "bof3/ui/game00_internal.h"

/* @behavior updates the world-front position and enters main state 2 when it
 * reaches coordinates (-682, 512).
 * @source 0x801981D4
 * @status exact
 * @match 100.00
 * @residual none
 */
void updateWorldPosition(void) {
  stepWorldPositionTarget();
  if (D_801492D8 == -682 && D_801492DC == 512) {
    D_80143BB0 = 0;
    frontMainState = 2;
    frontPhaseIndexState = 0;
  }
}
