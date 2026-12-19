#include "bof3/ui/game00_internal.h"

/* @source 0x801B8234
 * @behavior set state byte and dispatch the current work handler
 * @status exact
 * @match 100.00
 * @residual none
 */

void publishModeAndDispatch(void)
{
  publishedWorkRecordState[0x12B] = 2;
  modePublishHandlerTable[((u8*)g_game_work)[3]]();
}
