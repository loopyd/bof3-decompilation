#include "bof3/ui/game00_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);


/* @source 0x8019A7D4
 * @behavior clears work-area status bytes then clears work flags
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateWorkStatusFlags(void) {
  struct GameWorkArea* work = g_game_work;
  work->unk_5F = 0;
  work->unk_5E = 0;
  work->unk_5D = 0;
  stateClearWorkHead();
}
