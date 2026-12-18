#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void renderScratchLevelTile(s32 arg0);
void publishRecordsOtRun(void);

/* @source 0x801F2C84
 * @behavior Entry 1 of the state byte 1 handler run at 0x801F507C. It decrements
 *           the countdown byte 0x09 of the work record published at the
 *           scratchpad pointer cell 0x1F800044; while the decremented countdown
 *           stays non-zero it derives the shared fade level as the complement of
 *           count * 255 / 90 and writes that byte into the three level bytes
 *           0x5F, 0x5E and 0x5D of the record. On the frame the countdown reaches
 *           zero it stores 2 into the state byte 0x01 so the dispatcher moves to
 *           entry 2. Both arms then call the overlay tile renderer 0x801F2DF4
 *           with blend rate 2 and the overlay record publisher 0x801F2ED8.
 *           Takes no arguments and returns nothing; its 0x18-byte frame only
 *           keeps $ra at 0x10 across the two calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceScratchLevelFade(void) {
  u8* work;
  u8 count;
  s32 level;

  scratchpadWorkPointer[9]--;
  work = scratchpadWorkPointer;
  count = work[9];
  if (count != 0) {
    level = ~((s32)count * 255 / 90);
    work[0x5f] = level;
    work[0x5e] = level;
    work[0x5d] = level;
  } else {
    work[1] = 2;
  }
  renderScratchLevelTile(2);
  publishRecordsOtRun();
}
