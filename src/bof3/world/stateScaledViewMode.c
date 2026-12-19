#include "bof3/bof3.h"

/* @source 0x1F800044 @kind data */
extern u8* D_1F800044;

/* @source 0x80148210 @kind unknown */
extern u8* workCounterRecordState;

/* @source 0x80146258 @kind data */
extern u16 D_80146258;

/* @source 0x801ABBA8 @kind function */
extern void armFrontendRecord(u8* record, u8 level);

/* @source 0x801F3B24
 * @behavior Overlay handler word at 0x801F4908, entry 5 of the pointer run
 *           based at 0x801F48F4. It loads the scratchpad work record pointer
 *           from the cell 0x1F800044, forms the signed difference between
 *           fixed-point constant 0x1C0000 and the record word at +0x38 and
 *           shifts it right by 15. When that value is zero it skips the arming
 *           block. Otherwise it stores level 1 into work-record byte +8,
 *           stores the absolute value of the shifted difference into byte +7 of
 *           the record published through 0x80148210, and calls armFrontendRecord
 *           with the published record and a fresh load of work byte +8 as the
 *           level. On both paths it sets bit 3 of the shared world-flag
 *           halfword 0x80146258 and returns. It takes no arguments, returns
 *           nothing and reserves 0x18 bytes of frame with $ra at 0x10. The span
 *           0x801F3B24-0x801F3BAB is one complete function with its own
 *           prologue and one jr $ra epilogue, so it is neither data nor a
 *           fragment; an exact and a masked-jal scan of the extracted payloads
 *           under out/binaries found no twin, so the clone lever was declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateScaledViewMode(void) {
  s32 value;
  s32 magnitude;

  value = (s32)(0x1C0000u - FIELD_REF(u32, D_1F800044, 0x38)) >> 15;
  if (value != 0) {
    D_1F800044[8] = 1;
    magnitude = (value >= 0) ? value : -value;
    workCounterRecordState[7] = magnitude;
    armFrontendRecord(workCounterRecordState, D_1F800044[8]);
  }
  D_80146258 |= 8;
}
