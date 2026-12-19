#include "bof3/world/area03004_internal.h"

/* @behavior when the area gate is clear, advances its counter and initializes
 * bytes 2 and 3 of the current scratch work record.
 * @source 0x801DD90C
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeDispatchCounterClear(void) {
    u8* work;

    if (panelPhaseState == 0) {
        frontendStepState++;
        work = scratchpadWorkPointer;
        work[2] = 1;
        scratchpadWorkPointer[3] = 0;
    }
}
