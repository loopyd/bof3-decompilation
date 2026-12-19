#include "bof3/ui/shop00_internal.h"

/**
 * @source 0x801DEE20
 * @behavior Resets the shop phase state when the global gate is clear.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetShopStateGate(void) {
  if (frontModeGate == 0) {
    phaseTimer = 0;
    D_80148650 = 1;
    D_80148651 = 0;
    D_80148652 = 0;
    shopTransitionCodeState = 1;
  }
}
