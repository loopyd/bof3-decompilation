#include "bof3/world/area02713_internal.h"
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */

/* @behavior polls the shared loader on 0x80144E98 with request 0x17: when the
 * poll succeeds it sets the local scratch byte at offset 2 to 3 and runs
 * 0x801F33A8, otherwise it advances that byte and emits the two fixed world
 * markers through `emitMarkerPair`.
 * @source 0x801F3164
 * @status exact
 * @match 100.00
 * @residual none
 */
void pollLoaderRequest(void) {
  if (testSharedFlagBit((u32)recordCallbackState, 0x17) != 0) {
    WORLD00_AREA027_SCRATCH_PTR[2] = 3;
    renderAnchorMarker();
  } else {
    WORLD00_AREA027_SCRATCH_PTR[2] += 1u;
    emitMarkerPair();
  }
}
