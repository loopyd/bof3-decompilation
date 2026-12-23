#include "bof3/bof3.h"

extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 workRecordTable[]; /* @source 0x80146888 @kind data */

/* @source 0x801F78E0
 * @behavior Handles work-byte-1 state 1 through the table at 0x801FCF50.
 * While work byte 9 is nonzero, sets bit 0x40 of the lead byte of the
 * 0x98-byte record selected by work byte 11, then decrements work byte 9.
 * At zero, clears that bit, clears the lead bytes of the records selected
 * by work bytes 3 and 4, and sets work byte 1 to 2. Reloads the scratchpad
 * work pointer after each record store to preserve alias-sensitive accesses.
 * Takes no arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickSelectedRecords(void) {
  u8 *work;
  u32 addressOrIndex;

  work = scratchpadWorkPointer;
  if (work[9] != 0) {
    u32 offset = work[11] * 0x98;
    workRecordTable[offset] = workRecordTable[offset] | 0x40;
    scratchpadWorkPointer[9]--;
  } else {
    u32 offset = work[11] * 0x98;
    workRecordTable[offset] = workRecordTable[offset] & ~0x40;
    /* Each previous value is consumed before reuse. PSX pointers fit u32;
     * the unsigned byte record index times 0x98 cannot overflow. */
    addressOrIndex = (u32)&workRecordTable[scratchpadWorkPointer[3] * 0x98];
    *(u8 *)addressOrIndex = 0;
    addressOrIndex = scratchpadWorkPointer[4];
    workRecordTable[addressOrIndex * 0x98] = 0;
    scratchpadWorkPointer[1] = 2;
  }
}
