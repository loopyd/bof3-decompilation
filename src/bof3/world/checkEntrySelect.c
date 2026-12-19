#include "bof3/world/area03004_internal.h"

/* @source 0x801E0680
 * @behavior Under the three shared gates, return success when work byte 6 is 0x16 and
 * the shared low nibble matches the mode, or when matchesProjectedWorkBounds
 * accepts the original x, y, signed-counter and byte-range arguments. On every
 * failure path, set work handler byte 1 to 1 and return zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 checkEntrySelect(void) {
  Area030WorkRecord* workRecord;
  u8* sharedByteAddress;
  u8* sharedEntryBase;
  u8* sharedBytes;
  u8 sharedByteValue;
  s32 referenceByte;

  if (entryStateTable == 4 && activeRecordIndexState == 0xFF && workRecordTypeTable == 3) {
    if (scratchpadWorkPointer[6] == 0x16 && (limitRecordPointerState[0x0E] & 0xF) == entryStateTable) {
      return 1;
    }
    sharedBytes = limitRecordPointerState;
    sharedByteAddress = (u8*)&entryLimitTable;
    sharedByteValue = *sharedByteAddress;
    /* The sharedBytes byte enters the range difference as a promoted word value. */
    referenceByte = sharedBytes[0x0F];
    sharedEntryBase = sharedByteAddress - 7;
    workRecord = (Area030WorkRecord*)scratchpadWorkPointer;
    if (matchesProjectedWorkBounds(workRecord->x_34, workRecord->y_38, workRecord->counter_3E,
                      (u8)(sharedByteValue - referenceByte + 3),
                      sharedEntryBase) != 0) {
      return 1;
    }
  }
  scratchpadWorkPointer[1] = 1;
  return 0;
}
