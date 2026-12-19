#include "bof3/ui/game00_internal.h"

/*
 * @behavior Dispatches the handler table (0x801C80EC) indexed by the
 * work-area byte (work+0x01), then sets the shared state byte to 2.
 * @source 0x8019AC34
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchWorkShadow(void)
{
    workShadowHandlerTable[g_game_work->unk_01]();
    D_80149333 = 2;
}
