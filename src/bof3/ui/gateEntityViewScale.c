#include "bof3/ui/game00_internal.h"

/* @behavior runs the preceding update, then starts the follow-up operation when
 * the active work region is zero and neither input status has bit 3 set.
 * @source 0x801C24D0
 * @status exact
 * @match 100.00
 * @residual none
 */
void gateEntityViewScale(void) {
  advanceWorkProjection();

  if (g_game_work->field_05 == 0 &&
      ((D_80146258 | D_8014625A) & 8u) == 0) {
    scaleEntityView();
  }
}
