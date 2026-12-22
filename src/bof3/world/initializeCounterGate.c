#include "bof3/world/area03004_internal.h"

/* @behavior When the guard byte is clear, advances the area state and
 * initializes scratch-record bytes 2 and 3.
 * @source 0x801DDB74
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeCounterGate(void)
{
    u8* counter;

    if (viewGateState == 0) {
        counter = &frontendStepState;
        *counter = *counter + 1;
        scratchpadWorkPointer[2] = 1;
        scratchpadWorkPointer[3] = 0;
    }
}
