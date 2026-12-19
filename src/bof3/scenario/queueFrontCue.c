#include "bof3/bof3.h"

void queueFrontendCue(u16 arg0);

/* @source 0x801FCD38
 * @behavior Queues the front-end cue 0x209 through queueFrontendCue and then returns -1 to the caller.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 queueFrontCue(void) {
  queueFrontendCue(0x209);
  return -1;
}
