#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801B3670
 * @behavior Calls stepWorkMotionState and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runWorkStepService(void) {
  stepWorkMotionState();
}
