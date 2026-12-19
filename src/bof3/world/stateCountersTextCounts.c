#include "bof3/world/area03004_internal.h"

/* @source 0x801DA92C
 * @behavior AREA030 mode-entry sharedStep: stores 1 in the shared state byte
 * selectionPhaseState, increments the shared sharedStep counter byte modeEntryStepState, advances the
 * shared selection counter selectionCount, stores 1 in byte 6 of the dispatchWork
 * record published at the scratchpad cursor 0x1F800044, clears the four
 * textSlotCounterTable slot character counters, clears record byte 0x07 and (before the
 * func_8014D8D4(3) call) record byte 0x0B, then increments record byte 3.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountersTextCounts(void) {
    u8 sharedStep;
    u8 sharedCount;
    u8* dispatchWork;
    u8* textCountPtr;
    u8* sharedStepByte;
    u8* flagWork;
    s32 one;
    s32 textSlotIndex;

    textSlotIndex = 3;
    textCountPtr = textSlotCounterTable + 3;
    sharedStepByte = modeEntryStepState;
    do {
        sharedStep = sharedStepByte[0];
        sharedCount = selectionCount;
        do {
            flagWork = scratchpadWorkPointer;
        } while (0);
    } while (0);
    one = 1;
    selectionPhaseState = one;
    do {
        sharedStep++;
        do {
            sharedCount++;
        } while (0);
    } while (0);
    sharedStepByte[0] = sharedStep;
    selectionCount = sharedCount;
    flagWork[6] = one;
    for (; textSlotIndex >= 0; textSlotIndex--) {
        *textCountPtr-- = 0;
    }
    scratchpadWorkPointer[7] = 0;
    scratchpadWorkPointer[0x0B] = 0;
    func_8014D8D4(3);
    dispatchWork = scratchpadWorkPointer;
    dispatchWork[3]++;
}
