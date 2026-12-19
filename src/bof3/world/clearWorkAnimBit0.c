#include "bof3/bof3.h"

extern void* workRecordCursorState; /* @source 0x80146884 @kind data */

/* @source 0x801F2E74
 * @behavior Clears bit 0 of the byte at offset 0x74 of the work record
 * published at 0x80146884. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearWorkAnimBit0(void) {
  u8* record;

  record = workRecordCursorState;
  record[0x74] &= 0xFE;
}
