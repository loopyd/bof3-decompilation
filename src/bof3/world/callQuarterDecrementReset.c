#include "bof3/bof3.h"

extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind data */
extern void renderRingQuadFan(s32 arg0); /* @source 0x801F3F04 */
extern void stateClearWorkHead(void); /* @source 0x80196070 */

/* @source 0x801F3E94
 * @behavior Fourth handler in the table at 0x801F4634, indexed by work byte 2.
 * Calls 0x801F3F04 with the unsigned work byte 9 shifted right by two, then
 * decrements that byte at byte width. Re-reads the work-record pointer after
 * the call and the byte store. If the stored byte is below 8, calls the shared
 * work-area reset helper at 0x80196070. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callQuarterDecrementReset(void) {
  u8* work;
  u8* step;

  renderRingQuadFan(scratchpadWorkRecord[9] >> 2);
  work = scratchpadWorkRecord;
  work[9] -= 1;
  step = scratchpadWorkRecord;
  if (step[9] < 8) {
    stateClearWorkHead();
  }
}
