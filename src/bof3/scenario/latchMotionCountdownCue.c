#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
extern u8 D_801FDFC8;

void queueFrontendCue(u32 cue);

/* @source 0x801F8764
 * @behavior Handler entry for one work-table record. When the shared flag byte
 * at 0x801FDFC8 is clear it first checks the scratchpad work object's byte at
 * offset 0x06: a zero byte calls the shared cue dispatcher at 0x8015DF18 with
 * cue 0x201, and either way the flag is then set to 1. It then advances the
 * record byte at offset 0x03 by 6, decrements the unsigned countdown byte at
 * offset 0x02, adds 0x40000 to the record word at offset 0x08 and adds that
 * updated word into the record word at offset 0x14; when the decremented
 * countdown reads zero it clears the record byte at offset 0x00. Takes the
 * record pointer in $a0, returns nothing, and its 0x18-byte frame keeps $ra and
 * $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void latchMotionCountdownCue(u8* object) {
  u8 countdown;

  if (D_801FDFC8 == 0) {
    if (workPointerCell[6] == 0) {
      queueFrontendCue(0x201);
    }
    D_801FDFC8 = 1;
  }
  countdown = (u8)(object[2] - 1);
  object[2] = countdown;
  *(s32*)(object + 0x08) += 0x40000;
  *(s32*)(object + 0x14) += *(s32*)(object + 0x08);
  object[3] = (u8)(object[3] + 6);
  if (countdown == 0) {
    object[0] = 0;
  }
}
