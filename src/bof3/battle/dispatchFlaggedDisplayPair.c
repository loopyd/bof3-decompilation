#include "bof3/battle/battle03_internal.h"

/* @source 0x801E6724
 * @behavior sets the temporary battle global, dispatches one of two local
 * handlers selected by work byte 1, then restores the global.
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchFlaggedDisplayPair(void)
{
    Battle03Handler handlers[2] = { initializeDisplayWork, stateQueuedSlotReady };

    dispatchContextState = 0x800F0800;
    ((Battle03Handler*)handlers)[SPAD_PTR_SLOT(u8, 0x44)[1]]();
    dispatchContextState = 0x800D3800;
}
