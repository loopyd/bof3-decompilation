#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F6EC
 * @behavior Reads the current flag word, clears D_801EC2EE, sets flag 0x2000,
 * calls resolveBattlerDamageAmount with state values and 0xFFFF, and stores the doubled
 * signed halfword result to D_8014639C.record[2].
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlag2000StoreDoubled(void)
{
    volatile u16* flags;
    s16 result;
    u16 flag_value;
    u32 arg0;

    flags = &localReadyFlags;
    flag_value = *flags;
    D_801EC2EE = 0;
    do {
        *flags = flag_value | 0x2000;
        arg0 = actingBattlerWorkIndex;
    } while (0);
    result = resolveBattlerDamageAmount(arg0, D_80146394, 0xFFFF);
    *((volatile s16*)D_8014639C.record + 2) = (s16)((s32)result * 2);
    D_80145558 = 5;
}
