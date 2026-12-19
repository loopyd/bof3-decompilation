#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801D9C4C
 * @behavior When shared halfword 0x80143C40 is zero, clears byte 0x8014419E and
 * increments shared byte 0x80144199 and work byte 3.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSharedCountersGate(void)
{
  u8* work;

  if (frontModeGate == 0) {
    selectionPhaseState = 0;
    D_80144199[0]++;
    work = scratchpadWorkPointer;
    work[3]++;
  }
}
