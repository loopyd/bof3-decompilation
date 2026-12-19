#include "bof3/battle/battle03_internal.h"

/* @source 0x801E57C8
 * @behavior Sets frontend mode 4 and increments the volatile global battle byte when state bit 0 is set and gate 0xBD matches.
 * @status exact
 * @match 100.00
 * @residual none
 */
void enterFrontendMode(void) {
    if ((battleStateFlags & 1) != 0 && frontEndGate == 0xBD) {
        setFrontLocalMode(4);
        battleDispatchStep = battleDispatchStep + 1;
    }
}
