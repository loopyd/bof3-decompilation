#include "bof3/ui/game00_internal.h"

/* @behavior Advances the active work record along its route: the route byte
 * at 0x08 selects the base step 0x20 for routes 2 and 6 and 0x10 otherwise,
 * scaled by the workHandlerFactorTable[record[0x11C]] divisor and doubled while world
 * flag 0x1000 of D_80146258 is set. The route tables routeStepXTable/routeStepYTable
 * scaled by that divisor are stored into the 0x0C/0x10 velocity words and
 * added once to the 0x34/0x38 coordinates, producing the projected sample
 * through func_80154F78 and, when scratchpadTypeFlagsTable[0] is set, func_80154F28; the
 * signed delta from the 0x3E counter divided by the step is stored at 0x14.
 * @source 0x801C2538
 * @status partial
 * @match 87.93
 * @residual Both divisions lack the original trap checks, shortening the
 * branch spans across the missing instructions.
 */
void advanceWorkProjection(void) {
  struct GameWorkArea* projected;
  struct GameWorkArea* work;
  u8 divisor;
  s32 x;
  s32 y;
  s16 result;

  divisor = workHandlerFactorTable[publishedWorkRecordState[0x11C]];
  if (g_game_work->route_index_08 == 2 || g_game_work->route_index_08 == 6) {
    g_game_work->pad_09[0] = 0x20;
  } else {
    g_game_work->pad_09[0] = 0x10;
  }
  g_game_work->pad_09[0] = (u8)((u32)g_game_work->pad_09[0] / (u32)divisor);
  if ((D_80146258 & 0x1000) != 0) {
    g_game_work->pad_09[0] = (u8)(g_game_work->pad_09[0] << 1);
  }
  work = g_game_work;
  work->field_0C = routeStepXTable[work->route_index_08 * 2] * (s32)divisor;
  work->field_10 = routeStepYTable[work->route_index_08 * 2] * (s32)divisor;
  x = work->coord_x_34 + work->field_0C * (s32)work->pad_09[0];
  y = work->coord_y_38 + work->field_10 * (s32)work->pad_09[0];
  result = func_80154F78(x, y, work->route_index_08);
  if (scratchpadTypeFlagsTable[0] != 0) {
    result = func_80154F28(x, y);
  }
  projected = g_game_work;
  projected->unk_14 = ((s16)result - *(s16*)&projected->counter_3E) / (s32)projected->pad_09[0];
}
