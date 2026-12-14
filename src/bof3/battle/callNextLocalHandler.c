#include "bof3/battle/battle03_internal.h"

/* @behavior selects the next local-state handler from one of two tables and calls
 * it immediately.
 * @source 0x801DF8AC
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS callNextLocalHandler(void) {
  Battle03Handler handler;

  if ((BATTLE_LOCAL_WORD_128(BATTLE_LOCAL_WORK_PTR) & 1u) != 0u) {
    handler = defaultClassHandler;
  } else {
    handler = scratchTimerHandlers[BATTLE_LOCAL_BYTE_79(BATTLE_LOCAL_WORK_PTR)];
  }

  handler();
}
