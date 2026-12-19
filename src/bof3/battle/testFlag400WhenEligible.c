#include "bof3/battle/battle03_internal.h"

/* @source 0x801DD704
 * @behavior Returns zero when the eligibility helper succeeds; otherwise tests selected flag-record bit 0x400.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 testFlag400WhenEligible(u8 arg0) {
    if (checkBattlerInactiveFlag4000(arg0) == 0) {
        return ((battlerFlagRecords[arg0].flags_00 & 0x400) + 1) <= 1;
    }

    return 0;
}
