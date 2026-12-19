#include "bof3/world/area03004_internal.h"

/* @source 0x801DDE2C
 * @behavior Updates limitRecordPointerState to modePanelRecordTable + 20 * lowerEquipmentIndexState when that
 * index byte is nonzero, and setupFrontScriptHooks to frontScriptRecordTable + 10 * upperEquipmentIndexState
 * when that index byte is nonzero. Leaves each cursor unchanged for a
 * zero index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCursorsNonzeroIndices(void)
{
    u8 index;

    index = lowerEquipmentIndexState;
    if (index != 0) {
        limitRecordPointerState = &modePanelRecordTable[index * 20];
    }

    index = upperEquipmentIndexState;
    if (index != 0) {
        setupFrontScriptHooks = (s8*)&frontScriptRecordTable[index * 10];
    }
}
