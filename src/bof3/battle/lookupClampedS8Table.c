#include "bof3/battle/battle15_internal.h"

/* @source 0x800A7648
 * @behavior Adds 2 to signed index, clamps it to [0,4], then returns clampedS8Table[index].
 * @status exact
 * @match 100.00
 * @residual none
 */
s8 lookupClampedS8Table(s8 index) {
    index += 2;
    if (index < 0) {
        index = 0;
    }
    if (index >= 5) {
        index = 4;
    }
    return clampedS8Table[index];
}
