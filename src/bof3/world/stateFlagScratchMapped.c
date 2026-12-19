#include "bof3/bof3.h"

extern u8* workRecordCursorState; /* @source 0x80146884 @kind data */
extern u8 workRecordField79Table; /* @source 0x80145F09 @kind data */
extern u8 fieldRecordIndexTable[]; /* @source 0x80181B10 @kind table */
extern u8 exeFlagBank[]; /* @source 0x80144F28 @kind data */
extern u8* workRecordSlot; /* @source 0x1F800044 @kind data */

extern void setSharedFlagBit(void* bitmap, s32 bit_index);
extern void activateCellPrimitives(s32 arg0, s32 arg1);

/* @source 0x801F4A98
 * @behavior Clears bit 0 of byte +0x74 in the record published at 0x80146884.
 *           If table 0x80181B10 indexed by byte 0x80145F09 yields 5, calls
 *           0x8015B580 with the shared flag bank 0x80144F28 and bit index 0x30,
 *           calls 0x8015507C with (1, 0x0B), then clears byte 0 of the record
 *           published at scratchpad pointer cell 0x1F800044. Takes no arguments
 *           and returns nothing; helper 0x8015507C retains its unknown role.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlagScratchMapped(void) {
  u8* record;

  record = workRecordCursorState;
  record[0x74] &= ~1u;
  if (fieldRecordIndexTable[workRecordField79Table] == 5) {
    setSharedFlagBit(exeFlagBank, 0x30);
    activateCellPrimitives(1, 0x0B);
    workRecordSlot[0] = 0;
  }
}
