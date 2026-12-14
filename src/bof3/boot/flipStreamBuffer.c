#include "bof3/boot/logo_internal.h"

/*
 * @source 0x801CE8DC
 * @behavior publishes the LOGO display environment selected by the double
 * buffer index streamDisplayIndex through PutDispEnv, then flips the index for the next
 * frame.
 * @status exact
 * @match 100.00
 * @residual none
 * live comparison is instruction- and byte-exact.
 */
void flipStreamBuffer(void) {
  s32 index;

  index = streamDisplayIndex;
  PutDispEnv(&streamDisplayEnvironments[index]);
  streamDisplayIndex = streamDisplayIndex ^ 1;
}
