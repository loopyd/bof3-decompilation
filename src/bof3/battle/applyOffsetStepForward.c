#include "bof3/battle/battle15_internal.h"

/* @source 0x8009B794
 * @behavior Applies the indexed signed coordinate offsets while the gate is clear.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyOffsetStepForward(void)
{
    u32 index;
    s16 *x;
    s16 *y;

    if (viewGateState == 0) {
        x = &renderCellXState;
        y = &renderCellYState;
        viewScaleState = 0x40;
        index = D_801462EC * 2;
        *x += D_800B44C0[index];
        *y += D_800B44C0[index + 1];
        D_801462E4 += 1;
    }
}
