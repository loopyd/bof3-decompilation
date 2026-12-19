#include "bof3/battle/battle15_internal.h"

extern void sumActiveEntryCosts(void); /* @source 0x800A82F8 */

/*
 * @source 0x800A5164
 * @behavior Rebuilds the active byte list at activeEntryListState from the three entries
 *   of the four-byte grid cell addressed by the gridRowOffsetState/gridColumnOffsetState pair,
 *   keeping every entry that is not the 0xFF sentinel and counting the kept
 *   entries in activeListMatchCount, then refreshes the list accumulator through
 *   sumActiveEntryCosts, stores 2 into panelPresetStepState, sets bit 2 of local work field
 *   unk_128 and advances the substate byte D_801462E4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void collectGridEntriesAccumulator(void) {
  u8 *countAddress;
  u8 *count;
  s16 *pair;
  u8 *counter;
  u8 index;
  u8 value;

  countAddress = &activeListMatchCount;
  *countAddress = 0;
  index = 0;
  pair = &gridRowOffsetState;
  do {
    value = activeGridCellTable[pair[0] + pair[1]][index];
    if (value != 0xFF) {
      activeEntryListState[index] = value;
      count = &activeListMatchCount;
      *count = *count + 1;
    }
    index++;
  } while (index < 3);
  sumActiveEntryCosts();
  panelPresetStepState = 2;
  D_801EBF08_PTR->unk_128 |= 4;
  counter = &D_801462E4;
  *counter = *counter + 1;
}
