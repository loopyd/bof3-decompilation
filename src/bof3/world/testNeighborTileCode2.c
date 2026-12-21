#include "bof3/bof3.h"

/* Front-end state entry and progress byte of the shared main executable.
 * @source 0x801448EB @kind data
 */
extern u8 uiMode; /* @source 0x801448EB */
/* @source 0x801448EC @kind data */
extern u8 fairyProgress; /* @source 0x801448EC */

/* Shared front-end startup helper of the main executable. */
void startFrontendSession(void); /* @source 0x8015C088 */

/* Map code probe of the shared main executable. */
extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F3118
 * @behavior Tests the map cell at the supplied packed signed coordinate pair
 *           through readMapCellCode and, when the corresponding low halves are
 *           nonzero, the cells one column further, one row further and both
 *           one column and one row further, counting probes whose low byte is
 *           0xA6. When the count is nonzero it runs the shared front-end
 *           startup helper, writes 0x36 to 0x801448EB and 0 to 0x801448EC and
 *           returns 1; otherwise it returns 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 testNeighborTileCode(s32 x, s32 y) {
  u8 count;
  s32 tile;
  s32 hit;

  tile = 0xA6;
  hit = (readMapCellCode(x >> 16, y >> 16) & 0xFF) == tile;
  count = hit;
  if ((x & 0xFFFF) != 0) {
    if ((readMapCellCode((x >> 16) + 1, y >> 16) & 0xFF) == tile) {
      count = hit + 1;
    }
  }
  if ((y & 0xFFFF) != 0) {
    if ((readMapCellCode(x >> 16, (y >> 16) + 1) & 0xFF) == 0xA6) {
      count = count + 1;
    }
  }
  if (((x & 0xFFFF) != 0) && ((y & 0xFFFF) != 0)) {
    if ((readMapCellCode((x >> 16) + 1, (y >> 16) + 1) & 0xFF) == 0xA6) {
      count = count + 1;
    }
  }
  if (count != 0) {
    startFrontendSession();
    uiMode = 0x36;
    fairyProgress = 0;
    return 1;
  }
  return 0;
}
