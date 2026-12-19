#include "bof3/bof3.h"

/* Record pointer cell of the shared main executable, outside this payload. */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind data */

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Overlay query at 0x801F56B0: returns the index of the work-party candidate
 * byte matched by a live work record, or 0xFF when none matches. */
u8 queryWorkCandidateIndex(void);

/* Shared main-executable helper at 0x801A17A0. This body passes it the record
 * published through workCounterRecordState; its role is not established by these bytes. */
void func_801A17A0(void* record);

/* @source 0x801F560C
 * @behavior Overlay handler, entry 0 of the code-pointer run at 0x801F5D08 in
 *           this payload's textbin blob and reached only through a word there.
 *           It queries the work-party candidate index through
 *           queryWorkCandidateIndex, stores that index plus 2 into the halfword
 *           at +0x08 of the record published at the global pointer cell
 *           0x80148210 and hands that record to the shared helper
 *           func_801A17A0. It then clears bit 0x10 of the record's byte 0 and
 *           reads byte 0x07 of the work record published at the scratchpad
 *           pointer cell 0x1F800044: when bit 0x04 of that byte is set it
 *           clears bit 0x20 of the record's byte 0, otherwise it sets that bit.
 *           Takes no arguments, returns nothing and uses a 0x18-byte frame that
 *           keeps only the return address at 0x10. The roles of the record
 *           flags and of the shared helper stay described by offset and
 *           address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishWorkCandidateState(
    void) {
  u8* work;
  u8 index;

  index = queryWorkCandidateIndex();
  *(u16*)(workCounterRecordState + 8) = index + 2;
  func_801A17A0(workCounterRecordState);
  workCounterRecordState[0] &= 0xEF;
  work = scratchpadWorkPointer;
  if ((work[7] & 4) != 0) {
    workCounterRecordState[0] &= 0xDF;
  } else {
    workCounterRecordState[0] |= 0x20;
  }
}
