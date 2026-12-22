#include "bof3/world/area03004_internal.h"

/* @behavior clears the scratch work-record action byte after setting its
 * state byte when both area flags are zero.
 * @source 0x801DAE84
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeStepGate(void) {
    u8 nextWorkState;

    if (viewGateState != 0) {
        return;
    }
    nextWorkState = 1;
    if (selectionMode != 0) {
        return;
    }
    scratchpadWorkPointer[2] = nextWorkState;
    scratchpadWorkPointer[3] = 0;
}
