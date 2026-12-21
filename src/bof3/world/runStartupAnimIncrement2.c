#include "bof3/bof3.h"

extern void* workRecordCursorState; /* @source 0x80146884 @kind data */

void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F2E44
 * @behavior Entry 6 of the target handler table at 0x801F37AC: runs the shared
 * front-end startup helper 0x8015C088, clears bit 0 of the byte at offset 0x74
 * of the work record published at 0x80146884 with an `andi 0xFE`
 * read-modify-write, then increments that record's unsigned halfword at offset
 * 0x7E in place. The pointer cell 0x80146884 is re-read after the byte store, so
 * the increment goes through the record published then rather than the one whose
 * bit 0 was just cleared. Takes no arguments and returns nothing; the 0x18-byte
 * frame keeps only $ra because the record pointer is never held across the call.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: all 0x54 bytes match the lifted
 * world04/area191/13 function 0x801F30DC byte for byte, including the
 * `jal 0x8015C088` target, so this file clones that source with only the
 * function name changed.
 */
void runStartupAnimIncrement(
    void) {
  u8* record;

  startFrontendSession();
  record = workRecordCursorState;
  record[0x74] &= ~1u;
  record = workRecordCursorState;
  *(u16*)(record + 0x7E) += 1;
}
