#include "bof3/bof3.h"

/* @source 0x801F44A4 @kind unknown — cursor into the 8-entry, 0x60-byte-stride
 * record table that starts at 0x800E486C. The lifted sibling at 0x801F3834 and
 * this function both publish the table base into it, the free-record finder at
 * 0x801F3B98 walks it to the first record whose lead byte is zero, and the
 * spawn step at 0x801F395C publishes the record that finder returns. */
extern u8* D_801F44A4;

s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void renderProjectedTrail(u8* record);

/* @source 0x801F3870
 * @behavior Publishes the base 0x800E486C of the eight-entry,
 *           0x60-byte-stride record table as the shared cursor D_801F44A4 and
 *           walks the table with an unsigned byte counter. For each entry
 *           whose lead byte at +0x00 reads nonzero it adds the word at +0x08
 *           to the position word at +0x28, adds the word at +0x0C to the word
 *           at +0x2C, stores the heading helper sampleMapHeight answer over that
 *           updated +0x28/+0x2C pair shifted left 16 into +0x30, calls the
 *           per-record trail drawer renderProjectedTrail with the cursor
 *           reloaded from the cell, decrements the byte at +0x01 as an
 *           unsigned byte, and clears the lead byte at +0x00 when that
 *           countdown reads zero. After every entry, active or not, it
 *           advances the cursor by 0x60 and loops while the counter stays
 *           below 8. Takes no arguments and returns nothing; its 0x28-byte
 *           frame holds $s0 at 0x20 and $ra at 0x24 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the publish is the `lui`/`ori` plus
 * `sw` pair that 0x801F3834 and 0x801F3B98 emit for the same literal, the
 * counter is an unsigned byte in a bottom-tested `andi`/`sltiu 8` loop like
 * the exact sibling 0x801F3834, the countdown group repeats the exact
 * pattern of 0x801F2DE0, and the heading store over the +0x28/+0x2C pair
 * repeats the exact statement shape of 0x801F395C. Every access reads
 * D_801F44A4 directly and the original reloads the cell after the calls and
 * after each byte store; the span 0x801F3870-0x801F395B is one complete
 * function with its own prologue and one jr $ra epilogue, so it is neither
 * data nor a fragment, and an exact plus masked-jal scan of the 398 payloads
 * under out/binaries found only the self match at payload offset 0xC70, so
 * the clone lever was declined. The original frame reserves 0x10 bytes past
 * the standard argument area that no original row accesses: the save offsets
 * sit at 0x20 and 0x24 under a 0x28 frame, so one unused local of exactly
 * that size carries the reservation and the declaration is flagged for
 * review.
 */
void stepActiveTrailRecords(void) {
  u8 scratch[0x10];
  u8 countdown;
  u8 i;

  D_801F44A4 = PSX_PTR(u8, 0x800E486Cu);
  i = 0u;

  do {
    if (D_801F44A4[0] != 0) {
      *(s32*)(D_801F44A4 + 0x28) =
          *(s32*)(D_801F44A4 + 0x28) + *(s32*)(D_801F44A4 + 0x8);
      *(s32*)(D_801F44A4 + 0x2C) =
          *(s32*)(D_801F44A4 + 0x2C) + *(s32*)(D_801F44A4 + 0xC);
      *(s32*)(D_801F44A4 + 0x30) =
          sampleMapHeight(*(s32*)(D_801F44A4 + 0x28),
                        *(s32*)(D_801F44A4 + 0x2C)) << 16;
      renderProjectedTrail(D_801F44A4);
      countdown = (u8)(D_801F44A4[1] - 1);
      D_801F44A4[1] = countdown;
      if (countdown == 0) {
        D_801F44A4[0] = 0;
      }
    }
    D_801F44A4 = D_801F44A4 + 0x60;
    i += 1u;
  } while (i < 8u);
}
