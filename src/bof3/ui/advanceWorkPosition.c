#include "bof3/ui/game00_internal.h"

/* @behavior Integrates the work record's current step into its position: the
 * work record published at scratchpad pointer slot 0x11 (0x1F800044) has the
 * signed delta words at 0x0C and 0x10 added into the coordinate words at 0x34
 * and 0x38, and the packed word at 0x14 added into the counter halfword at
 * 0x3E, truncating that sum to 16 bits.
 * @source 0x801C57B4
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceWorkPosition(void) {
  struct GameWorkArea* work;

  work = g_game_work;
  work->coord_x_34 += work->field_0C;
  work->coord_y_38 += work->field_10;
  work->counter_3E += work->unk_14;
}
