#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 pad-mask wrapper selected by the overlay's handler pointer
 * table: calls the target-local gate enterPadMaskGate with the shared pad mask
 * 0x50, discards the gate result, then calls the shared helper advanceFrontWorkSequence
 * without arguments and returns.
 * @source 0x801DC568
 * @status exact
 * @match 100.00
 * @residual none
 */
void enterPadMaskHandler(void) {
    enterPadMaskGate(0x50);
    advanceFrontWorkSequence();
}
