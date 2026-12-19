#include "bof3/battle/battle03_internal.h"

/* @source 0x801E30B8
 * @behavior Returns 0xFF when remainingBattlerCountState is 1; otherwise calls pickRandomUnblockedId with arg0 + 3 as u8.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 pickTargetOrFf(u8 arg0) {
    s32 result;

    if (remainingBattlerCountState == 1) {
        result = 0xFF;
    } else {
        result = pickRandomUnblockedId((u8)(arg0 + 3));
    }

    return result;
}
