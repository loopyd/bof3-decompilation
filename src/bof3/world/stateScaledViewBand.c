#include "bof3/bof3.h"

/* @source 0x1F800044 @kind data */
extern u8* D_1F800044;

/* @source 0x80148210 @kind unknown */
extern u8* workCounterRecordState;

/* @source 0x801ABBA8 @kind function */
extern void armFrontendRecord(u8* record, u8 level);

/* @source 0x801F3A20
 * @behavior Overlay handler word at 0x801F48FC, entry 2 of the pointer run
 *           based at 0x801F48F4. It loads the scratchpad work record pointer
 *           from the cell 0x1F800044, forms the signed difference between
 *           fixed-point constant 0x1D8000 and the record word at +0x38 and
 *           shifts it right by 15. When that value is zero it returns at once.
 *           Otherwise it stores the absolute value of the shifted difference
 *           into byte +7 of the record published through 0x80148210, stores
 *           level 5 into work-record byte +8 when the value is nonnegative and
 *           level 1 when it is negative (each arm reloading the scratchpad
 *           pointer cell), and calls armFrontendRecord with the published record
 *           and a fresh load of work byte +8 as the level. It takes no
 *           arguments, returns nothing and reserves 0x18 bytes of frame with
 *           $ra at 0x10. The span 0x801F3A20-0x801F3AB3 is one complete
 *           function with its own prologue and one jr $ra epilogue, so it is
 *           neither data nor a fragment; an exact and a masked-jal scan of the
 *           extracted payloads under out/binaries found no twin, so the clone
 *           lever was declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateScaledViewBand(void) {
  s32 value;
  s32 magnitude;

  value = (s32)(0x1D8000u - FIELD_REF(u32, D_1F800044, 0x38)) >> 15;
  if (value != 0) {
    magnitude = (value >= 0) ? value : -value;
    workCounterRecordState[7] = magnitude;
    if (value < 0) {
      D_1F800044[8] = 1;
    } else {
      D_1F800044[8] = 5;
    }
    armFrontendRecord(workCounterRecordState, D_1F800044[8]);
  }
}
