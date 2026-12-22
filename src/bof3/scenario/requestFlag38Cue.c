#include "bof3/bof3.h"

/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x80146867 @kind data */
extern u8 D_80146867;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* @source 0x80146876 @kind data */
extern u16 frontStepCountdownState;
/* Shared main-RAM front-end flag bank, passed by address to the bit helpers. */
extern u8 exeFlagBank; /* @source 0x80144F28 */

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void startFrontendSession(void); /* @source 0x8015C088 */
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */

/* @source 0x801FD178
 * @behavior Overlay handler reached only indirectly (no in-image `jal` targets
 * it): it first tests bit 6 of the shared flag word D_8014686C through
 * testSharedFlagBit and answers -1 when that bit reads clear; it then tests bit 9 of
 * the same word and answers -1 when that bit reads set. Only when bit 6 is set
 * and bit 9 is clear does it continue: it sets bit 0x26 of the shared main-RAM
 * flag bank exeFlagBank through setSharedFlagBit, runs the shared front-end startup
 * helper startFrontendSession, clears the shared main-RAM bytes D_80146866 and
 * D_80146867, sounds the shared cue helper queueFrontendCue with 0x202, advances
 * the shared sub-state byte D_80146875 to 1 and clears the shared halfword
 * frontStepCountdownState, and answers 1. It takes no arguments and the 0x18-byte frame only
 * keeps $ra across the calls; both -1 exits materialise their constant in their
 * branch delay slot while the 1 outcome is materialised once in $v0 (the return
 * value) and once in $v1 (the D_80146875 store). Both rejection tests are the
 * short-circuit chain `testSharedFlagBit(D_8014686C, 6) == 0 ||
 * testSharedFlagBit(D_8014686C, 9) != 0`, which the original lays out as the two
 * direct branch-to-epilogue tests with their -1 answers in the delay slots and
 * no separate negative tail block; a pair of separate early-return `if`s
 * measured 35/36 instructions at 144 bytes with the return constant after the
 * stores. The 144 bytes take the
 * flag-bank and clear tail of the exact sibling stateFlagClearProgress and the
 * conditional -1/1 return shape of the exact sibling waitProgressRequestPrimary,
 * with this span's own bit indices 6 and 9, bank bit 0x26, cue 0x202 and
 * sub-state 1 read from its own bytes. The name is this target's existing map
 * row for the address.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestFlag38Cue(void) {
  if (testSharedFlagBit(D_8014686C, 6) == 0 ||
      testSharedFlagBit(D_8014686C, 9) != 0) {
    return -1;
  }
  setSharedFlagBit((u32)&exeFlagBank, 0x26);
  startFrontendSession();
  D_80146866 = 0;
  D_80146867 = 0;
  queueFrontendCue(0x202);
  D_80146875 = 1;
  frontStepCountdownState = 0;
  return 1;
}
