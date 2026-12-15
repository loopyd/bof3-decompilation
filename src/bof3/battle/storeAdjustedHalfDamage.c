#include "bof3/battle/battle15_internal.h"

/* @source 0x8009EACC
 * @behavior sets flag 0x2000, calls resolveBattlerDamageAmount with state values and 0xFFFF,
 * then stores half the result plus one into D_8014639C.record[2].
 * @status exact
 * @match 100.00
 * @residual none
 */
void storeAdjustedHalfDamage(void)
{
    volatile u16* flags;
    s16 result;
    u32 new_var;

    flags = &localReadyFlags;
    do {
        *flags |= 0x2000;
        new_var = actingBattlerWorkIndex;
    } while (0);
    result = resolveBattlerDamageAmount(new_var, D_80146394, 0xFFFF);
    D_8014639C.record[2] = (result >> 1) + 1;
}
