#include "bof3/core/slus_internal.h"

/* @behavior captures the current vertical-blank counter for the boot frame.
 * @source 0x8014B17C
 * @status exact
 * @match 100.00
 * @residual none
 */
void captureBootVsync(void) {
  bootCallbackVsyncState = VSync(1);
}
