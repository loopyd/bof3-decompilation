#include "bof3/ui/game00_internal.h"

/* @behavior Steps the active work record's motion countdown at 0x09. A
 * nonzero countdown is decremented, advanceWorkPosition advances the work position,
 * and when the decremented byte 0x09 equals the record byte 0x0A the sprite
 * row at 0x80035600 + (field_05 << 6) is passed to func_80166C48 with mode 0
 * before advanceFrontWorkSequence runs; that path reports 0. A zero countdown
 * instead releases the route through func_8014D8D4, clears the work motion,
 * clears record byte 0x12B, publishes 1 as the work-area unk_01 byte, clears
 * flags_02, pad_03 and field_04, and reports 1.
 * @source 0x801C5474
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stepWorkMotionState(void) {
  struct GameWorkArea* work;
  u8 step;

  if (g_game_work->pad_09[0] == 0) {
    func_8014D8D4(g_game_work->route_index_08);
    stateClearWorkMotion();
    publishedWorkRecordState[0x12B] = 0;
    g_game_work->unk_01 = 1;
    g_game_work->flags_02 = 0;
    g_game_work->pad_03 = 0;
    g_game_work->field_04 = 0;
    return 1;
  }
  work = g_game_work;
  work->pad_09[0] = work->pad_09[0] - 1;
  advanceWorkPosition();
  work = g_game_work;
  if (work->pad_09[0] == work->pad_09[1]) {
    func_80166C48((u8*)(0x80035600u + ((u32)work->field_05 << 6)), 0);
  }
  advanceFrontWorkSequence();
  return 0;
}
