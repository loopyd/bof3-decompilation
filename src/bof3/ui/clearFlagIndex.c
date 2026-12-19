#include "bof3/ui/game00_internal.h"

/*
 * @behavior Unless state byte D_80143BB0 is 2, clears bit 0x20 in the
 * record byte at publishedWorkRecordState+0x118 and clears work-area byte 0x03.
 * @source 0x801B6FDC
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearFlagIndex(void)
{
    if (D_80143BB0 != 2) {
        publishedWorkRecordState[0x118] &= 0xDF;
        g_game_work->pad_03 = 0;
    }
}
