#include "bof3/scenario/scena16_internal.h"

/* @behavior seeds one routed setup path and enters secondary state 2 on success.
 * @source 0x801F6EB0
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRouteEffectRearm(void) {
  if (testSharedFlagBit(D_8014686C, 0) == 0) {
    D_8014832E = 0u;
    setSharedFlagBit(D_8014686C, 0);
    startFrontendSession();
    D_80146874 = 2;
  }

  if (frontSideRouteState == 2) {
    D_8014832E = 0x1fu;
    func_8015C100();
  }
}
