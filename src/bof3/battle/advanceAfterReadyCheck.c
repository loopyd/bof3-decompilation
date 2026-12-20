#include "bof3/battle/battle03_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801E6BC8
 * @behavior increments scratch work state after a successful battle predicate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceAfterReadyCheck(void)
{
    u8** scratch_slots;

    if ((u8)advanceFrontWorkSequence() != 0u) {
        scratch_slots = SPAD_PTR_TABLE(u8);
        scratch_slots[0x11][1]++;
        scratch_slots = SPAD_PTR_TABLE(u8);
        scratch_slots[0x11][9] = 0x10;
    }
}
