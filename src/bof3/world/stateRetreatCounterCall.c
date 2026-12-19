#include "bof3/bof3.h"

extern u16 areaStepCounter; /* @source 0x8014932A @kind unknown */
extern u8 D_80149333;

void queueFrontendCue(u16 cue);

/* @source 0x801F5D80
 * @behavior Overlay counter step: reads the shared halfword counter at
 *           0x8014932A, stores 2 in the shared byte at 0x80149333,
 *           subtracts 0x14 from the counter, then calls queueFrontendCue with
 *           0x200. The byte's finer role and the callee's purpose are
 *           unverified here; inherited cue vocabulary is not role proof.
 *           Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRetreatCounterCall(void) {
  u16 count;

  count = areaStepCounter;
  D_80149333 = 2;
  areaStepCounter = (u16)(count - 0x14);
  queueFrontendCue(0x200);
}
