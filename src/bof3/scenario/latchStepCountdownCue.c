#include "bof3/bof3.h"

extern u8 D_801FDFC4;
void queueFrontendCue(u32 cue);

/* @source 0x801F86BC
 * @behavior Handler entry for one work-table record: it advances the record
 * byte at offset 0x03 by 6 unconditionally, decrements the unsigned countdown
 * byte at offset 0x02 and, when the decremented byte reads zero, re-arms that
 * countdown from the record byte at offset 0x04 and increments the record state
 * byte at offset 0x01. When that expiry happens while the shared flag byte at
 * 0x801FDFC4 is clear it also calls the shared cue dispatcher at 0x8015DF18
 * with cue 0x200 and sets that flag to 1. Takes the record pointer in $a0,
 * returns nothing, and its 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void latchStepCountdownCue(u8* object) {
  u8 countdown;

  object[3] = (u8)(object[3] + 6);
  countdown = (u8)(object[2] - 1);
  object[2] = countdown;
  if (countdown == 0) {
    object[2] = object[4];
    object[1]++;
    if (D_801FDFC4 == 0) {
      queueFrontendCue(0x200);
      D_801FDFC4 = 1;
    }
  }
}
