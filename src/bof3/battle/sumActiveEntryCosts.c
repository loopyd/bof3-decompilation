#include "bof3/battle/battle15_internal.h"

/* @source 0x800A82F8
 * @behavior Zeroes the byte accumulator at entryCostAccumulator, then adds the mapped
 *   value of every active list byte into it, once per entry of the active
 *   byte count.
 * @status exact
 * @match 100.00
 * @residual none
 */
void sumActiveEntryCosts(void)
{
  u8 listIndex;
  u32 entryCount;
  u8 *accumulatorAddress;
  u8 *accumulator;

  listIndex = 0;
  entryCount = activeListMatchCount;
  accumulatorAddress = &entryCostAccumulator;
  *accumulatorAddress = 0;
  if (entryCount != 0) {
    accumulator = accumulatorAddress;
    do {
      *accumulator += entryCostTable[activeEntryListState[listIndex]];
      listIndex++;
    } while (listIndex < activeListMatchCount);
  }
}
