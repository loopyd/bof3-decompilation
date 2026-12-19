#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801AD6BC
 * @behavior Dispatches the handler selected by the work area's field_04.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchCallback5Steps(void) {
  GameEntry0DispatchSet handlers = dispatchCallbackHandlerTable;

  handlers.handlers[g_game_work->field_04]();
}
