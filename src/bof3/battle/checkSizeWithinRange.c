#include "bof3/battle/battle15_internal.h"

/* @behavior Returns 1 when both unsigned axis differences fit within size
 * and the low half of the height difference fits within size >> 8.
 * @source 0x800AF6B8
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 checkSizeWithinRange(u32 x, u32 y, s32 z, u32 size) {
    BattleWork *work;
    u32 plane;
    u32 halfSize;
    u32 axis34Bound;
    u32 axis38Bound;

    work = (BattleWork *)g_battle_work;
    plane = work->unk_3E + (size >> 9) - (z >> 16);
    halfSize = size >> 1;
    axis34Bound = work->range_axis_34 + halfSize - x;
    axis38Bound = work->range_axis_38 + halfSize - y;
    if (size >= axis34Bound && size >= axis38Bound && (size >> 8) >= (plane & 0xFFFF)) {
        return 1;
    }
    return 0;
}
