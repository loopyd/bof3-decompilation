#include "bof3/world/area03004_internal.h"

/* @source 0x801DDF7C
 * @behavior AREA030 pad-mask gate: returns 0 when the shared pad state word
 * GAME_FRONT_PAD_STATE shares no bit with the caller's mask; otherwise it requests
 * frontend mode 2 through setFrontLocalMode, stores 8 in byte 2 and clears byte 3
 * of the scratch work record published at the scratchpad cursor 0x1F800044,
 * and returns 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 enterPadMaskGate(u16 mask) {
    if ((GAME_FRONT_PAD_STATE & mask) != 0) {
        setFrontLocalMode(2);
        scratchpadWorkPointer[2] = 8;
        scratchpadWorkPointer[3] = 0;
        return 1;
    } else {
        return 0;
    }
}
