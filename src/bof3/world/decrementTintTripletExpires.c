#include "bof3/bof3.h"

extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

void renderFullscreenTintTile(void);

/* @source 0x801F3374
 * @behavior Overlay step handler, entry 3 of the local state-byte-1 handler
 * table D_801F45F8 at 0x801F45F8. Re-reads the scratchpad work object
 * published through the pointer cell at 0x1F800044 and decrements its countdown
 * byte +0x09. While the countdown remains nonzero it subtracts 6 from the tint
 * channel bytes +0x5D, +0x5E and +0x5F, re-reading the cell before each
 * channel; when the countdown reaches zero it stores 4 into the work object
 * state byte +0x01, and every path then draws the full-screen tint tile through
 * renderFullscreenTintTile at 0x801F3438. Takes no arguments and returns
 * nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementTintTripletExpires(void) {
  u8* countdown;
  u8* work;

  countdown = D_1F800044;
  countdown[9]--;
  work = D_1F800044;
  if (work[9] != 0) {
    work[0x5D] -= 6;
    work = D_1F800044;
    work[0x5E] -= 6;
    work = D_1F800044;
    work[0x5F] -= 6;
  } else {
    work[1] = 4;
  }
  renderFullscreenTintTile();
}
