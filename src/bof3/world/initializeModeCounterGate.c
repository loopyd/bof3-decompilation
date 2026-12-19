#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801DDCF8
 * @behavior Advances the area counter and seeds two scratch-record bytes while
 * the shared state is clear.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeModeCounterGate(void)
{
  u8* counter;

  if (frontModeGate == 0) {
    counter = &frontendStepState;
    (*counter)++;
    scratchpadWorkPointer[2] = 1;
    scratchpadWorkPointer[3] = 0;
  }
}
