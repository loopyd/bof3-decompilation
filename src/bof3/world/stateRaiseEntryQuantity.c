#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DB554
 * @behavior When the shared count is 4, compare the indexed byte with the selected
 * record's unsigned halfword at 0x90. If the byte is smaller, copy the
 * halfword's low byte and set extraIconFlagState. Request cue 0x102, seed countdown 8
 * and advance a fresh work byte 3. Always step the pair sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRaiseEntryQuantity(void) {
  u8* dispatchWork;
  u8 valueIndex;
  u32 recordValue;

  if (selectionCount == 4) {
    valueIndex = workRecordTable[activeRecordIndexState].unk_02[4];
    recordValue = *(u16*)&workRecordTable[activeRecordIndexState].unk_90[0];
    if (entryAvailabilityTable[valueIndex] < recordValue) {
      entryAvailabilityTable[valueIndex] = recordValue;
      extraIconFlagState = 1;
    }
    queueFrontendCue(0x102);
    dispatchWork = scratchpadWorkPointer;
    dispatchWork[9] = 8;
    dispatchWork = scratchpadWorkPointer;
    dispatchWork[3]++;
  }
  advanceFrontWorkSequence();
}
