#include "bof3/ui/game00_internal.h"

extern s32 probeIncreasedSpeedRoute(s32 x, s32 y, s32 route);
extern s32 probeBaseSpeedRoute(s32 x, s32 y, s32 route);

/* @behavior projects the supplied coordinates along the active scratch route,
 * dispatches by movement speed, and returns the low byte of the result.
 * @source 0x801A1BC0
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 projectRoutePosition(struct GameWorkArea* position) {
  struct GameWorkArea* work;
  s32                  route;
  u8                   speed;
  s32                  x;
  s32                  y;
  s32                  result;
  s32                  increasedY;
  s32                  increasedX;
  s32                  startX;

  work = g_game_work;
  route = work->route_index_08 & 7;
  speed = work->speed_70;
  startX = position->coord_x_34;
  x = startX + routeOffsetXTable[route * 2] * (s32)(speed + 1);
  increasedX = x;
  y = position->coord_y_38 + routeOffsetYTable[route * 2] * (s32)(speed + 1);
  increasedY = y;
  if (speed == 0) {
    result = probeBaseSpeedRoute(x, y, route);
  } else {
    result = probeIncreasedSpeedRoute(increasedX, increasedY, route);
  }
  return result & 0xff;
}
