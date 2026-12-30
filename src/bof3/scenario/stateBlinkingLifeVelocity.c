#include "bof3/bof3.h"
#include <rand.h>

/* Published scratch work object: the original materialises this cell with a
 * lui plus an offset load, so the cell is its own fixed-address symbol. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Active effect-record count of this payload's data blob: it sits inside the
 * Splat `textbin` run at 0x801D3918, so the generated undefined_syms_auto.txt
 * row already names it and no map row is owed. The exact lift at 0x801D34F0
 * walks the same records up to this halfword and the lift at 0x801D30AC raises
 * it once per emitted record. */
extern u16 D_801D40A8; /* @source 0x801D40A8 @kind data */

/* Resident sound-cue dispatcher of the shared main executable at 0x8015DF18: it
 * consumes one cue id and returns nothing. The exact siblings of the same
 * dispatcher run declare the same word argument. */
extern void dispatchSoundCue(u32 cue_id);

/* @source 0x801D32F4
 * @behavior Seeding step handler of this overlay: entry 8 of the eleven-word
 *           code-pointer run at 0x801D397C that the dispatcher 0x801D2DEC
 *           indexes with work byte +0x1. It first fills a sixteen-byte stack
 *           array with the alternating byte pattern 0, 1 and keeps it as the
 *           blink-flag source of the record walk. Through the two literal bases
 *           0x800EA200 and 0x800EA206 it then walks the ten-byte effect records
 *           of the shared array up to this payload's own count halfword
 *           0x801D40A8, advancing both bases by the 0xA stride. Every sixteenth
 *           pass, and therefore on the first one, it runs a sixteen-pass random
 *           shuffle of that stack array with two independent `rand() & 0xF`
 *           draws per swap, then restarts the flag cursor at zero. Each record
 *           takes its blink
 *           flag byte 0 from the cursor and advances it, draws its velocity pair
 *           bytes 8 and 9 from two more `rand() & 0xF` draws and orders the pair
 *           so byte 8 holds the larger draw and byte 9 the negated smaller one,
 *           arms its life byte 1 with `(rand() & 0x1E) + 0xA`, and pre-adds the
 *           velocity scaled by that life to the position halfwords 4 and 6, the
 *           offsets the record draw at 0x801D34F0 subtracts from again. When the
 *           walk is done it re-reads the scratchpad cell for the countdown byte
 *           at +0x9, arms it with 0x50, re-reads the cell once more and advances
 *           work byte +0x1 by one behind the cue dispatch of 0x20C. The cell is
 *           loaded twice because the first store may alias it. Takes no
 *           arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateBlinkingLifeVelocity(void) {
  u8 pattern[16];
  struct Effect {
    u8 flag, life;
    u16 unk_02, x, y;
    s8 vx, vy;
  } *record;
  u16 i;
  u16 cursor;
  u16 first;
  u16 second;
  u8 swap;

  for (i = 0; i < 16; i++) {
    pattern[i] = i & 1;
  }
  record = PSX_PTR(struct Effect, 0x800EA200);
  cursor = 0;
  for (i = 0; i < D_801D40A8; record++, i++) {
    if ((i & 0xF) == 0) {
      for (cursor = 0; cursor < 16; cursor++) {
        first = rand() & 0xF;
        second = rand() & 0xF;
        swap = pattern[second];
        pattern[second] = pattern[first];
        pattern[first] = swap;
      }
      cursor = 0;
    }
    record->flag = pattern[cursor++];
    record->vx = rand() & 0xF;
    record->vy = rand() & 0xF;
    if (record->vx < record->vy) {
      record->vx ^= record->vy;
      record->vy ^= record->vx;
      record->vx ^= record->vy;
    }
    record->vy = -record->vy;
    record->life = (rand() & 0x1E) + 0xA;
    record->x += record->vx * record->life;
    record->y += record->vy * record->life;
  }
  D_1F800044[9] = 0x50;
  D_1F800044[1] = D_1F800044[1] + 1;
  dispatchSoundCue(0x20C);
}
