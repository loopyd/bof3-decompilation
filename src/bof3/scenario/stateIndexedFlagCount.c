#include "bof3/bof3.h"

extern u8 D_80181B1A;
extern u8 fieldRecordFlagTable[]; /* @source 0x8014496F */
extern u8 D_80146254;

void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FE6DC
 * @behavior Clears bit 0 of the byte at fieldRecordFlagTable plus 0xA4 times the
 * unsigned index D_80181B1A, clears the shared work-record count D_80146254,
 * then calls the effect-reset helper tearEffectById with id 7. This is entry 4
 * of the callback table at 0x801FE9C0; it ignores the dispatcher's arguments.
 * The indexed byte's wider role is unknown. The helper's return is ignored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateIndexedFlagCount(void) {
    s32 offset;

    offset = D_80181B1A * 0xA4;
    fieldRecordFlagTable[offset] = fieldRecordFlagTable[offset] & 0xFE;
    D_80146254 = 0;
    tearEffectById(7);
}
