#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801D9C9C
 * @behavior Advances the shared counters and clears work byte 3 in mode 4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvancePhaseRestart(void)
{
  u8* work;

  if (D_80144199[0] == 4) {
    work = scratchpadWorkPointer;
    frontendStepState++;
    work[2]++;
    scratchpadWorkPointer[3] = 0;
  }
}
