#include "bof3/bof3.h"

/* @source 0x1F800044 @kind unknown */
extern u8* scratchpadWorkRecord;
/* @source 0x80143F00 @kind unknown */
extern u16 D_80143F00;
/* @source 0x80146250 @kind unknown */
extern u8* publishedWorkRecordState;

s32 slotRotatingUntilHolds(
    s32 x, s32 y, u8 slot);
extern s8 findProjectedWorkSlot(s32 x, s32 y, s32 range); /* @source 0x801BDE14 */
extern void gateEntityViewScale(void); /* @source 0x801C24D0 */
void func_801B0DFC(void);

/* @source 0x801F5268
 * @behavior Returns one only when the world state halfword 0x80143F00 is 0x79
 * and the range-1 record lookup at the work position words 0x34 and 0x38 of the
 * scratchpad pointer cell 0x1F800044 resolves a slot that the facing step of
 * 0x801F5028 reports as settled. On that path it runs the shared update at
 * 0x801C24D0, decrements work byte 0x09, runs 0x801B0DFC, writes 1 to byte
 * 0x12B of the record published at 0x80146250 and sets work byte 0x02 to 1.
 * Any other world state, or a facing step that reports zero, returns zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 workTowardResolvedSlot(void) {
  if (D_80143F00 != 0x79 ||
      (slotRotatingUntilHolds(
           *(s32*)(scratchpadWorkRecord + 0x34),
           *(s32*)(scratchpadWorkRecord + 0x38),
           findProjectedWorkSlot(*(s32*)(scratchpadWorkRecord + 0x34),
                         *(s32*)(scratchpadWorkRecord + 0x38), 1)) & 0xFF) == 0) {
    return 0;
  }
  gateEntityViewScale();
  scratchpadWorkRecord[9] -= 1;
  func_801B0DFC();
  publishedWorkRecordState[0x12B] = 1;
  scratchpadWorkRecord[2] = 1;
  return 1;
}
