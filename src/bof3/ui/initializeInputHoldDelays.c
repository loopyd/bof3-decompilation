#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801C3204
 * @behavior Initializes two input hold-delay bytes from the current indexed record flags.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeInputHoldDelays(void)
{
  u8* work;
  u8 index;

  work = publishedWorkRecordState;
  index = work[0x13C];
  if (inputRecordFlagTable[index].flags & 0x80) {
    work[0x118] = 10;
  }

  work = publishedWorkRecordState;
  index = work[0x13C];
  if (inputRecordFlagTable[index].flags & 0x20) {
    work[0x119] = 40;
  }
}
