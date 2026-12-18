#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every access re-reads this cell,
 * because a byte store through the record may alias it. */
extern u8* D_1F800044;

/* Local level band renderer at 0x801F2F44, lifted in this target as
 * renderLevelBandQuads, so only the prototype the call site needs is declared
 * here. */
void renderLevelBandQuads(s32 level);

/* Shared world-marker queue, absent from the shipped headers. */
extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F2E28
 * @behavior Entry 3 of the state-byte-+0x02 dispatch table at 0x801F3930 that
 *           the dispatcher 0x801F2C04 indexes: passes the constant level 7 as
 *           the single level argument of the local eight-row quad renderer at
 *           0x801F2F44, then increments the work record's countdown byte +0x09.
 *           When the incremented countdown reaches 0x1F the same path queues one
 *           shared world-marker block through 0x801A4BC0 at the record's
 *           halfwords +0x36 and +0x3A with size zero, clamps the countdown back
 *           to 0x1F and bumps the dispatch state byte +0x02, handing the next
 *           frame to entry 4 of the same table. The record pointer published by
 *           the scratchpad pointer cell 0x1F800044 is re-read once per group, as
 *           the original does. Takes no arguments and returns nothing; the
 *           0x18-byte frame holds only the saved return address at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderLevelMarkerClamp(void) {
  u8* countdown;
  u8* step;
  u8* reset;
  u8* handler;

  renderLevelBandQuads(7);
  countdown = D_1F800044;
  countdown[9]++;
  step = D_1F800044;
  if (step[9] >= 0x1F) {
    func_801A4BC0(*(s16*)(step + 0x36), *(s16*)(step + 0x3A), 0);
    reset = D_1F800044;
    reset[9] = 0x1F;
    handler = D_1F800044;
    handler[2]++;
  }
}
