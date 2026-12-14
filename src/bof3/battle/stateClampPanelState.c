#include "bof3/battle/battle03_internal.h"

/* @source 0x801E915C
 * @behavior Clamps the panel state halfword at +0x6 to 0xC8 and advances byte
 * +0x3 when it is below 0xC9, otherwise subtracts 4 from the state, then
 * forwards both signed panel halfwords to drawBattlerStatusColumns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClampPanelState(void) {
    u8* panel = (u8*)battlePanelRoot;
    s16 state = FIELD_REF(s16, panel, 6);

    if (state < 0xC9) {
        FIELD_REF(s16, panel, 6) = 0xC8;
        FIELD_REF(u8, panel, 3)++;
    } else {
        FIELD_REF(s16, panel, 6) = state - 4;
    }
    drawBattlerStatusColumns(*(s16*)&((u8*)battlePanelRoot)[4], *(s16*)&((u8*)battlePanelRoot)[6]);
}
