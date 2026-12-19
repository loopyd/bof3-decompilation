#include "bof3/world/area03213_internal.h"

/* @behavior sets the shared flag areaStatusCode to -1 and, while the gate
 * byte areaMode is zero, writes 10, 5, and 0xFF to uiMode,
 * fairyProgress, and fairySlotIndexState.
 * @source 0x801F36A0
 * @status exact
 * @match 100.00
 * @residual none
 */
void setProgress5GateClear(void)
{
    areaStatusCode = 0xFFFF;
    if (areaMode == 0) {
        uiMode = 10;
        fairyProgress = 5;
        fairySlotIndexState = 0xFF;
    }
}
