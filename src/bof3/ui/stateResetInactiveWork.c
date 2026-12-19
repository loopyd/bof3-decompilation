#include "bof3/ui/game00_internal.h"

/* @behavior Work-state handler slot 3: when the recordTable slot selected by
 * work byte 0x0B carries an inactive flags byte (bit 0 clear), restores the
 * palette resource selected by work route byte 0x08 unless work byte 0x07
 * bit 3 is set, clears bit 0 of the anim state byte at work offset 0x74,
 * clears world flag 0x100 of D_80146258 and resets the work handler index to
 * 0.
 * @source 0x801AD218
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetInactiveWork(void) {
  struct GameWorkArea* work;

  if ((recordTable[g_game_work->field_0B].flags_00 & 1) == 0) {
    if ((g_game_work->unk_07 & 8) == 0) {
      selectRouteResource(g_game_work->route_index_08);
    }
    work = GAME_WORK_AREA_PTR;
    *(u8*)&work->anim_state_74 &= 0xFE;
    D_80146258 &= 0xFEFF;
    g_game_work->field_04 = 0;
  }
}
