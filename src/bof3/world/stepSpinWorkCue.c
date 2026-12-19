#include "bof3/world/area02414_internal.h"

/* @behavior overlay step: passes scratch-work byte 0x09 to drawSpinLine, then
 * advances that byte by two; once it reaches 0x80 it calls the shared cue
 * dispatcher 0x8015DF18 with 0x206, 0x20E and 0x203, restarts scratch-work
 * byte 0x09 at zero and advances scratch-work byte 0x01.
 * @source 0x801F2CB0
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepSpinWorkCue(void) {
  drawSpinLine(scratchpadWorkPointer[9]);
  scratchpadWorkPointer[9] += 2;

  if (scratchpadWorkPointer[9] >= 0x80u) {
    queueFrontendCue(0x206);
    queueFrontendCue(0x20E);
    queueFrontendCue(0x203);
    scratchpadWorkPointer[9] = 0;
    scratchpadWorkPointer[1]++;
  }
}
