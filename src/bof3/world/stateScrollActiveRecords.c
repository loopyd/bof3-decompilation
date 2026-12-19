#include "bof3/world/area03004_internal.h"

/* @behavior walks the 0x1E shared 0x98-byte work records at 0x80146888; for
 * every active record it publishes that record as the scratchpad cursor at
 * 0x1F800044 and runs the per-record scroll updater stateComputeScrollStep.
 * @source 0x801E09B4
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateScrollActiveRecords(void) {
    Area030WorkRecord *record;
    s32 recordIndex;

    for (recordIndex = 0; recordIndex < 0x1E; recordIndex++) {
        if (workRecordTable[recordIndex].flags_00 != 0) {
            record = &workRecordTable[recordIndex];
            scratchpadWorkPointer = (u8 *)record;
            stateComputeScrollStep();
        }
    }
}
