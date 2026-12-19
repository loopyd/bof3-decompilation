#include "bof3/ui/game00_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior ticks an animation-position counter, computes offset-adjusted
 *        coordinates, and sets a completion flag when the counter crosses a
 *        per-entity threshold.
 * @source 0x801C5558
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceAnimationPosition(void) {
  volatile struct GameWorkArea* work;
  u32 route;
  u16 counter;
  s32 speed;
  s32 offs_a;
  s32 offs_b;
  s16 result;
  s16 threshold;
  u8 threshold_index;

  work = g_game_work;
  counter = work->counter_3E;
  route = work->route_index_08;
  work->counter_3E = counter + 16;
  speed = work->speed_70 + 2;
  offs_a = routeOffsetXTable[route * 2] * speed;
  offs_b = routeOffsetYTable[route * 2] * speed;
  result = func_80154F28(work->coord_x_34 + offs_a, work->coord_y_38 + offs_b);
  threshold_index = publishedWorkRecordState[0x79];
  work = g_game_work;
  threshold = movementThresholds[threshold_index];
  if (FIELD_REF(s16, work, 0x3E) >= result - threshold) {
    work->flags_02 = 3;
  }
  advanceFrontWorkSequence();
}
