#include "bof3/world/area03213_internal.h"

/* @behavior updates work-area activity flags from the scratch cursor record.
 * @source 0x801F3480
 * @status exact
 * @match 100.00
 * @residual none
 * Clean-C shape: each flag update loads the record byte into `value`, applies
 * the bit operation to `value` as its own statement, and only then stores it.
 * Folding the operation into the store (`= value | 0x40`) keeps the scaled slot
 * offset in $v1 instead of the original $v0 and costs four instructions per
 * site; the split statement reproduces all 77 instructions and 308 bytes.
 */
void stateCountdownReleasePair(void) {
  s32 offset;
  u8 value;

  if (scratchpadWorkPointer[9] != 0) {
    offset = scratchpadWorkPointer[11] * 152;
    value = workRecordTable[offset];
    value |= 0x40;
    workRecordTable[offset] = value;
    scratchpadWorkPointer[9]--;
  } else {
    offset = scratchpadWorkPointer[11] * 152;
    value = workRecordTable[offset];
    value &= 0xBF;
    workRecordTable[offset] = value;
    offset = scratchpadWorkPointer[3] * 152;
    workRecordTable[offset] = 0;
    offset = scratchpadWorkPointer[4] * 152;
    workRecordTable[offset] = 0;
    scratchpadWorkPointer[1] = 2;
  }
}
