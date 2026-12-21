#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every access re-reads this cell,
 * because a byte store through the record may alias it. */
extern u8* D_1F800044;

/* Four-entry byte table of this overlay: the countdown seeds selected by the
 * two low bits of the work record's position halfwords +0x36 and +0x3A, read as
 * 0x55, 0x2D, 0x3C, 0x1E in the shipped payload.
 * @source 0x801F3944 @kind table
 */
extern u8 D_801F3944[];

/* Distance helper of the shared main executable: it takes a signed 16.16 word
 * pair as its two coordinates and answers their distance as a halfword. This
 * overlay stores the answer in the work record's halfword +0x3E. */
extern s32 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C */

/* Shared world-marker queue of the main executable: the sibling handlers of
 * this payload hand it a halfword pair and a size. */
extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* PsyQ libc random source, one roll per call. */
extern int rand(void);

/* @source 0x801F2C48
 * @behavior Entry 0 of the state-byte-+0x02 dispatch table at 0x801F3930 that
 *           the dispatcher 0x801F2C04 indexes. It reads the work record
 *           published by the scratchpad pointer cell 0x1F800044, hands its
 *           position word pair +0x34 and +0x38 to the shared distance helper
 *           sampleMapHeight and stores the answer into record halfword +0x3E. It
 *           then forms a two-bit index from the low bit of record halfwords
 *           +0x36 and +0x3A, the second bit shifted up by one, and reads the
 *           byte at that index of the four-entry countdown table 0x801F3944
 *           into record byte +0x0A. One rand() roll masked to 0x2F is added to
 *           that saved seed and stored into the countdown byte +0x09, so the
 *           record enters the next frame with a randomised countdown. It
 *           queues one shared world-marker block through func_801A4BC0 at the
 *           record's halfwords +0x36 and +0x3A with size zero, then bumps the
 *           dispatch state byte +0x02, handing the next frame to entry 1 of the
 *           same table. The record pointer published by the scratchpad pointer
 *           cell 0x1F800044 is re-read once per group, as the original does.
 *           Takes no arguments and returns nothing; the 0x18-byte frame holds
 *           only the saved return address at 0x10. The name follows the exact
 *           sibling selectLsbsOffsetCompare, which forms the same two-bit index
 *           from the same record halfwords to select its own countdown table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectLsbsCountdownRandom(void) {
  u8* from;
  u8* position;
  u8* countdown;
  u8* queue;
  u8* state;
  u8 seed;
  s32 distance;
  s32 roll;

  from = D_1F800044;
  distance = sampleMapHeight(*(s32*)(from + 0x34), *(s32*)(from + 0x38));
  position = D_1F800044;
  *(s16*)(position + 0x3E) = distance;
  seed = D_801F3944[((*(u16*)(position + 0x36) & 1) |
                     ((*(u16*)(position + 0x3A) & 1) << 1))];
  position[0xA] = seed;
  roll = rand();
  countdown = D_1F800044;
  countdown[9] = countdown[0xA] + (roll & 0x2F);
  queue = D_1F800044;
  func_801A4BC0(*(s16*)(queue + 0x36), *(s16*)(queue + 0x3A), 0);
  state = D_1F800044;
  state[2]++;
}
