#include "bof3/battle/battle03_internal.h"

/* @source 0x801E5768
 * @behavior When the shared battle state byte 0x80146328 has bit 0 set and the
 * front-end gate halfword 0x80143F04 reads 0xBD, requests front-selector
 * primary state 1 with secondary sub-state 0x19 in the shared bytes
 * 0x80146874/0x80146875, then runs the shared front-end startup helper
 * startFrontendSession and initializes the shared 5/3/0 mode tuple through
 * initModeTuple530; otherwise it does nothing. Registered as the battle hook
 * battleFrontHookState by setupFrontScriptHooks and invoked from the battle step func_801D6A14.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestFrontSelector(void) {
    if ((battleStateFlags & 1) != 0 && frontEndGate == 0xBD) {
        D_80146874 = 1;
        D_80146875 = 0x19;
        startFrontendSession();
        initModeTuple530();
    }
}
