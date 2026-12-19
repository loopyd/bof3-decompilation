#include "bof3/battle/battle15_internal.h"

/* @source 0x800A5120
 * @behavior When panelBandEnableState bit 0 is clear, sets state byte 0xE3 to 2, clears 0xE4, and clears bit 7 of 0xE5.
 * @status exact
 * @match 100.00
 * @residual none
 */
void enterState28Clear(void) {
    u8 *state;

    if (!(panelBandEnableState & 1)) {
        state = &selectionCursor;
        D_801462E3 = 2;
        D_801462E4 = 0;
        *state &= 0x7F;
    }
}
