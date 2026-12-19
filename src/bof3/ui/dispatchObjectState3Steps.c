#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801B78B4
 * @behavior Sets the active object's state and dispatches a work-area handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchObjectState3Steps(void)
{
  publishedWorkRecordState[0x12B] = 3;
  objectStateHandlerTable[((u8*)g_game_work)[3]]();
}
