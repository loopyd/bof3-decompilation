#include "bof3/bof3.h"

extern int rand(void);

void claimFreeRingDirection(s32 slot);

/* @source 0x801F3268
 * @behavior Shuffled ring spawner of this overlay: it fills a 16-byte stack
 *           list with the bytes 0 to 15, draws two masked rand values below 16
 *           per pass for 16 passes and swaps those list entries, then walks
 *           the shuffled list from index zero up to the unsigned low byte of
 *           its argument and calls this overlay ring-record spawn at
 *           0x801F31B0 for each slot, which claims a free record of the
 *           0x10-entry 0x28-byte-stride table at 0x800E4800 and seeds it from
 *           the ring position and direction tables at 0x801F364C and
 *           0x801F368C. A zero low byte of the argument skips the spawn loop.
 *           The two in-image callers are entry 4 at 0x801F2D6C, which passes
 *           the record count 2 every fifteenth frame of its countdown, and
 *           entry 7 at 0x801F2E7C, which passes the stage count from the byte
 *           table at 0x801F36F0, so the argument is a ring-record count and
 *           the shuffled slots are the ring slots of the 16-entry tables; the
 *           fixed-slot sibling at 0x801F2C80 lays down slots 6, 9 and 13 in
 *           slot order instead. It takes one argument, returns nothing and
 *           uses a 0x38-byte frame holding the 16-byte list plus the saved
 *           registers.
 * @status exact
 * @match 100.00
 * @residual none
 */
void spawnShuffledRingRecords(s32 count) {
  u8 order[16];
  u8 i;
  u8 slot_a;
  u8 slot_b;
  u8 temp;

  for (i = 0u; i < 0x10u; i++) {
    order[i] = i;
  }
  for (i = 0u; i < 0x10u; i++) {
    slot_a = rand() & 0xF;
    slot_b = rand() & 0xF;
    temp = order[slot_a];
    order[slot_a] = order[slot_b];
    order[slot_b] = temp;
  }
  for (i = 0u; i < ((u32)count & 0xFFu); i++) {
    claimFreeRingDirection(order[i]);
  }
}
