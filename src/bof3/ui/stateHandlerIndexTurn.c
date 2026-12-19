#include "bof3/ui/game00_internal.h"

/*
 * @behavior Runs the shared work-area service func_801C4EC4 and, when it
 * reports success, publishes handler index 3 into the work-area byte at
 * offset 0x03, the handler index of the turnCueHandlerTable/paletteArrivalHandlerTable dispatch tables.
 * @source 0x801B33C4
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateHandlerIndexTurn(void)
{
    if (func_801C4EC4() != 0u) {
        g_game_work->pad_03 = 3;
    }
}
