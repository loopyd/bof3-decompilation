#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801B9048
 * @behavior Set the active work mode and dispatch the handler selected by the
 * current game-work state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishModeAndDispatch2(void)
{
  publishedWorkRecordState[0x12B] = 6;
  alternateModePublishTable[g_game_work->pad_03]();
}
