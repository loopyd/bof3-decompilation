#include "bof3/battle/battle15_internal.h"

/* @source 0x800AF5FC
 * @behavior Tests a size word against a battle range record. The scratchpad
 *   work record's axis origins plus half the size, less the corresponding
 *   range origins, give two unsigned bounds. Returns 1 if the size reaches
 *   both bounds and the size shifted right by eight reaches the low 16 bits
 *   of the height difference plus the size shifted right by nine, else 0.
 * @status exact
 * @match 100
 * @residual none
 */
u32 checkSizeWithinRecord(BattleRange *range, u32 value) {
    BattleRange *work;
    u32 plane;
    u32 first;
    u32 second;

    work = (BattleRange *)g_battle_work;
    plane = work->unk_3E + (value >> 9) - range->unk_3E;
    first = work->range_axis_34 + (value >> 1) - range->range_axis_34;
    second = work->range_axis_38 + (value >> 1) - range->range_axis_38;
    if (value >= first && value >= second && (value >> 8) >= (plane & 0xFFFF)) {
        return 1;
    }
    return 0;
}
