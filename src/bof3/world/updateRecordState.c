#include "bof3/bof3.h"

extern void* workRecordCursorState;
extern u8 workRecordField79Table;
extern u8 exeFlagBank;
void setSharedFlagBit(void* arg0, s32 arg1);
void activateCellPrimitives(s32 arg0, s32 arg1);

/* @source 0x801F2C04
 * @behavior Clears bit 0 of the byte at +0x74 of the record published at 0x80146884, then,
 * when the shared state byte 0x80145F09 holds 5, dispatches sound cue 0x32 through
 * setSharedFlagBit with the shared parameter block 0x80144F28, cue 0x33 through activateCellPrimitives,
 * and clears the byte addressed by the scratchpad pointer at 0x1F800044.
 * @status exact
 * @match 100.00
 * @residual none
 */
void updateRecordState(void) {
  u8* record;
  s8* slot;

  record = workRecordCursorState;
  record[0x74] &= ~1u;
  if (workRecordField79Table == 5) {
    setSharedFlagBit(&exeFlagBank, 0x32);
    activateCellPrimitives(0x4E, 0x33);
    slot = *(s8**)0x1F800044;
    *slot = 0;
  }
}
