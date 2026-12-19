#include "bof3/bof3.h"

/* Shared front-end world position halfword reset to 0x100 and the shared
 * work-shadow halfword reset to 0x100 by this initializer. */
extern u16 D_801492D8; /* @source 0x801492D8 @kind unknown */
extern u16 D_8014932C; /* @source 0x8014932C @kind unknown */

/* Shared front-end work words zeroed by this initializer. */
extern u16 D_801492DC; /* @source 0x801492DC @kind unknown */
extern u16 D_801492DA; /* @source 0x801492DA @kind unknown */

/* Shared coordinate pair the mode arms seed with 0x48000 for the first word
 * and 0xA0000 (mode 0) or 0x640000 (nonzero mode) for the second. */
extern s32 D_80147A8C; /* @source 0x80147A8C @kind unknown */
extern s32 D_80147A90; /* @source 0x80147A90 @kind unknown */

/* Shared status byte the mode arms set to 1 (mode 0) or 2 (nonzero mode). */
extern u8 D_80147ACF; /* @source 0x80147ACF @kind unknown */

/* Shared front-end state-entry selector byte, countdown halfword and progress
 * byte this initializer arms after the mode setup. */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern u8 fairyProgress; /* @source 0x801448EC @kind data */
extern u16 frontendCountdownState; /* @source 0x801448EE @kind data */

/* Shared main-executable front-end mode switch outside this payload, called
 * with the mode class 0 or 1 this initializer selects. */
extern void func_801C601C(s32 mode); /* @source 0x801C601C @kind function */

/* @source 0x801F2E58
 * @behavior Initializes the shared front-end state for the mode byte passed in
 *           the argument. It stores 0x100 into the halfwords D_801492D8 and
 *           D_8014932C, zeroes the halfwords D_801492DC and D_801492DA and
 *           branches on the argument's low byte. Mode 0 stores 0x48000 into
 *           D_80147A8C and 0xA0000 into D_80147A90, writes 1 into the byte
 *           D_80147ACF and calls func_801C601C with 0; any nonzero mode stores
 *           the same 0x48000 into D_80147A8C, 0x640000 into D_80147A90,
 *           writes 2 into D_80147ACF and calls func_801C601C with 1. Both arms
 *           then store 0x96 into the countdown halfword frontendCountdownState, 0x27 into
 *           the byte uiMode and the argument's low byte into the progress
 *           byte fairyProgress. Takes one unsigned byte argument; the 0x18-byte
 *           frame saves $ra at 0x14 and $s0 at 0x10, $s0 holding the argument
 *           for the final store. The payload holds one call to this body, the
 *           jal at 0x801F2F68 inside requestFlag88Step, which passes 0x0A or
 *           0 in a0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initFrontendModeState(u8 mode) {
  D_801492D8 = 0x100;
  D_8014932C = 0x100;
  D_801492DC = 0;
  D_801492DA = 0;
  if (mode == 0) {
    D_80147A8C = 0x48000;
    D_80147A90 = 0xA0000;
    D_80147ACF = 1;
    func_801C601C(0);
  } else {
    D_80147A8C = 0x48000;
    D_80147A90 = 0x640000;
    D_80147ACF = 2;
    func_801C601C(1);
  }
  frontendCountdownState = 0x96;
  uiMode = 0x27;
  fairyProgress = mode;
}
