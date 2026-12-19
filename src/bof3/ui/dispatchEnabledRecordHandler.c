#include "bof3/ui/game00_internal.h"

/* @behavior dispatches the indexed handler at pendingRequestHandlerTable when enabled by
 * pendingRequestActiveState.
 * @source 0x801C0A68
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEnabledRecordHandler(void) {
  if (pendingRequestActiveState != 0) {
    pendingRequestHandlerTable[pendingRequestKindState]();
  }
}
