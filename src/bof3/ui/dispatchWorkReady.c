#include "bof3/ui/game00_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/*
 * @behavior Dispatches the handler table (0x801CD120) indexed by the
 * work-area flags byte (work+0x02) through a framed jalr call, then runs the
 * shared ready helper advanceFrontWorkSequence.
 * @source 0x801B2D90
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchWorkReady(void)
{
    workReadyHandlerTable[g_game_work->flags_02]();
    advanceFrontWorkSequence();
}
