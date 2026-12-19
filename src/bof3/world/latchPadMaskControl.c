#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 front-end state step: when the shared mode byte
 * entryStateTable holds 3 it stores 3 in byte 2 of the scratch inputWork record published
 * at the cursor 0x1F800044 and clears that record's byte 3; otherwise, while
 * the shared word entryDepthTable is clear, the shared pad state GAME_FRONT_PAD_STATE carries
 * 0x40 and the shared position entryPositionYTable sits above 0x110000, it steps that
 * position back by 0x4000. It then, while scratch record byte 0x0B is clear,
 * either latches the shared pad latchedMask D_80145AA4/0xA000 into the record word at
 * 0xC together with a -0x800/0x800 step word at 0x80143FD4 and arms record byte
 * 0x07 (when record byte 0x07 is clear), or, once that latched latchedMask no longer
 * intersects D_80145AA4 or the word at 0x80143FFC falls past 0xEFFFE after a
 * -0x60001 adjustment, clears the step word and arms record byte 0x0B; the
 * shared helper advanceFrontWorkSequence runs last.
 * @source 0x801DA78C
 * @status exact
 * @match 100.00
 * @residual none
 */
void latchPadMaskControl(void) {
  u32* sharedWords = (u32*)recordTable;
  u8* inputWork;

  if (entryStateTable == 3) {
    scratchpadWorkPointer[2] = 3;
    scratchpadWorkPointer[3] = 0;
  } else {
    if (entryDepthTable == 0 && (GAME_FRONT_PAD_STATE & 0x40) != 0 && entryPositionYTable > 0x110000) {
      entryPositionYTable -= 0x4000;
    }
    inputWork = scratchpadWorkPointer;
    if (inputWork[0x0B] == 0) {
      if (inputWork[0x07] == 0) {
        u32 latchedMask = D_80145AA4 & 0xA000;
        if (latchedMask != 0) {
          *(u32*)(inputWork + 0x0C) = latchedMask;
          sharedWords[3] = (latchedMask == 0x8000) ? -0x800 : 0x800;
          scratchpadWorkPointer[7] = 1;
        }
      } else {
        u32 activeMask = D_80145AA4 & *(u32*)(inputWork + 0x0C);
        if (activeMask == 0 || sharedWords[0x0D] - 0x60001u > 0xEFFFEu) {
          sharedWords[3] = 0;
          inputWork[0x0B] = 1;
        }
      }
    }
  }
  advanceFrontWorkSequence();
}
