#include "bof3/ui/game00_internal.h"

/* @behavior alternate GAME.EMI entry-0 callback loop installed by the title
 * finalize path; resets local loop state, then dispatches through the entry-0
 * callback table.
 * @source 0x80196F78
 * @status exact
 * @match 100.00
 * @residual none
 */
void altMainLoop(void) {
  const GameEntry0StateHandler* callbacks;

  frontMainState = 0u;
  frontPhaseIndexState = 0u;
  seedFrameDispatchState();
  func_80158E50();

  while (1) {
    callbacks = GAME_ALT_FRONT_CALLBACK_TABLE;
    yieldCallbackSlotScheduler(1u);
    callbacks[frontMainState]();
    func_80158C80();
  }
}
