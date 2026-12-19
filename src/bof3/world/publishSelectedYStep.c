#include "bof3/world/area03004_internal.h"

/* @source 0x801DAF18
 * @behavior Advance the shared selection counters, clear selectionCounterState and publish the
 * selected record's y word to D_8014930C. Call func_8015D4F8(0, 0, 100, 8),
 * select shared mode 7 and advance work byte 3.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The field-address temporary is load-bearing: taking the address of y_38
 * before the counter store keeps the 0x801E3208 index load and the 0x98 index
 * chain in the head block, so the selectionCount load/increment/store stay at
 * their original positions. Folding the subscript into the store statement
 * instead lets the -O2 scheduler sink the counter trio behind the index chain
 * and reuse v1 for it.
 */
void publishSelectedYStep(void) {
    u8 sharedCount;
    u8* work;
    s32* selectedY;

    selectionPhaseState = 2;
    sharedCount = selectionCount;
    selectionCounterState = 0;
    selectedY = &workRecordTable[activeRecordIndexState].y_38;
    selectionCount = sharedCount + 1;
    D_8014930C = *selectedY;
    func_8015D4F8(0, 0, 100, 8);
    work = scratchpadWorkPointer;
    selectionMode = 7;
    work[3]++;
}
