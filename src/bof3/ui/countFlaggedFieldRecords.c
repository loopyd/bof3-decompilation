#include "bof3/bof3.h"

extern u8 fieldRecordFlagTable[]; /* @source 0x8014496F @kind data */

/* @source 0x801D92B0
 * @behavior Counts records with bit 0 set in the seven bytes at 0x8014496F
 * spaced 0xA4 bytes apart. Returns the count as an unsigned byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 countFlaggedFieldRecords(void) {
    u8 count;
    s32 i;
    s32 offset;

    count = 0;
    i = 0;
    offset = 0;
next_record:
    if ((fieldRecordFlagTable[offset] & 1) != 0) {
        count++;
    }
    offset += 0xA4;
    i++;
    if (i < 7) {
        goto next_record;
    }
    return count;
}
