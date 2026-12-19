#include "bof3/battle/battle15_internal.h"

/* @source 0x8009E200
 * @behavior initializes the selected state record fields
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRecordFlag8Field6(void)
{
    *((volatile u8*)selectionRecordPointerState.record + 8) = 2;
    (*(s16*)((u32)selectionRecordPointerState.record + 6)) = -0x14;
}
