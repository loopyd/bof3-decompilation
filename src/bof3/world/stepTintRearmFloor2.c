#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell. The original re-materialises this cell
 * with its own `lui 0x1F80` / folded `lw 0x44($vN)` pair for every access group
 * after the opening one, so each group below reads the cell symbol again. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared work record published by the pointer cell at 0x80146884. This body
 * passes its effect byte at +0x93 to the shared helper 0x80196670 when the
 * tint channels reach the floor and consumes two units of its countdown
 * halfword at +0x7E on the non-floor arm. */
extern u8* workRecordCursorState; /* @source 0x80146884 @kind unknown */

/* Shared helper at 0x80196670, outside this overlay payload, called with the
 * shared work record's effect byte at +0x93 when the tint reaches the floor. */
extern void func_80196670(u8 arg0); /* @source 0x80196670 */

/* @source 0x801F2D0C
 * @behavior Entry 1 of this overlay's two-entry work-byte-4 handler table at
 * 0x801F37F8, the entry the byte-4 dispatch step at 0x801F2C04 calls once the
 * arming entry 0 (initWorkModeTint) has written 1 into handler byte +0x04.
 * Takes no arguments and returns nothing. It loads the work record published
 * through the scratchpad pointer cell 0x1F800044 and steps the three signed
 * tint channel bytes +0x5D, +0x5E and +0x5F down by two, skipping a channel
 * that already reads -0x80 so the floor is never crossed; the +0x5D group runs
 * on the first published record, the +0x5E group re-reads the cell before its
 * test and again inside its store arm, and the +0x5F group runs on the pointer
 * that last read left. It then adds 0x800 to each of the record words +0x40
 * and +0x44 and tests the word at +0x5C masked with 0xFFFFFF00 against
 * 0x80808000: when all three channel bytes read 0x80 the tint has reached its
 * -0x80 floor, so it reads the record published at the pointer cell 0x80146884,
 * hands that record's effect byte +0x93 to the shared helper func_80196670,
 * sets flag bit 0x40 of the work record byte +0x00 through a fresh cell read,
 * and stores zero into the handler byte +0x04 through another fresh cell read,
 * returning the record to handler index 0 of the same table. Otherwise it reads
 * the record published at 0x80146884 and decrements that record's countdown
 * halfword +0x7E by two. The 0x30-byte frame keeps only $ra at 0x28 and writes
 * no outgoing stack argument, since the one call passes its argument in $a0.
 *
 * Naming evidence: the local dispatcher callWorkHandlerTable at 0x801F2C04
 * indexes the two-entry table at 0x801F37F8 with record byte +0x04, whose
 * entries are 0x801F2C48 and this address (this target's reviewed Splat
 * annotation), so the zero this body stores into byte +0x04 re-arms handler
 * index 0, the entry that arms the same channels. The channel triplet at
 * 0x5D-0x5F and the -0x80 floor are the tint channels the exact main-executable
 * lifts offsetTintChannels at 0x801C29A0 and resetWorkTintChannels at 0x801B72B0
 * name as the record tint, and the mask 0x80808000 is the all-three-channels-at-
 * the-floor test offsetTintChannels returns. The exact lift stepTintRearmFloor at
 * 0x801F3740 in target emi/world03/area141/13 walks the same three channels down
 * to the same -0x80 floor and re-arms handler index 0 through the same byte +4,
 * so the role spelling is reused; this span additionally advances the
 * +0x40/+0x44 word pair and submits the effect byte at the floor, and the file
 * takes the numbered suffix because src/bof3/world/stepTintRearmFloor.c is
 * already claimed by that target. The roles of the 0x40/0x44 pair and of flag
 * bit 0x40 are not established for this overlay, so the name states no invented
 * role for them; the word pair stays described by offset and delta.
 *
 * Shape evidence: the signed-channel statement order, the `!= -0x80` test form
 * and the cell-reload placement of the three channel groups follow the exact
 * lift stepTintRearmFloor at 0x801F3740. The inline cell reads of the three
 * channel groups - the opening load materialised in $a0 with the -0x80 limit in
 * $a1, then a fresh cell read after each store - follow the exact lifts
 * raiseTintTripletConsume at 0x801F4C28 in target emi/world02/area108/14 and
 * stateAdvanceLevelRamp at 0x801F3920 in target emi/world00/area032/13, whose
 * channel arms spell the cell expression inline. The call-arm reload order -
 * the shared record's effect byte, then work byte 0x00 through a fresh cell
 * read, then work byte 0x04 through another fresh cell read - also follows
 * raiseTintTripletConsume, whose floor arm passes workRecordCursorState byte 0x93 to the
 * same helper 0x80196670 and stores zero into byte +0x04. The 0x30-byte frame
 * with $ra at 0x28 and the opening cell load before the frame setup follow
 * stateAdvanceLevelRamp. This span's own statements are the +0x800 updates of
 * the 0x40/0x44 pair, the 0x80808000 floor test placed after them, the flag-bit
 * store and the +0x7E countdown decrement of the 0x80146884 record, all written
 * from this span's own bytes.
 *
 * Measured in this lane: the first seed, which held the +0x5D group and the tail
 * through a `work` local and the +0x5E/+0x5F groups through a `tint` local (the
 * stepTintRearmFloor.c spelling), measured 53/71 instructions at the same
 * 284-byte size, first difference row 0 (`lui a1,0x1f80` against the original
 * `lui a0,0x1f80`) with 18 differing rows splitting the opening/5E/5F pointer
 * registers and the tail 0x80808000 mask constant between $a0 and $a1. Spelling
 * the three channel groups as inline cell expressions while keeping the tail
 * pointer local measured 71/71 instructions at 284 bytes, as did inlining the
 * tail, so the inline-channel plus tail-local shape is retained.
 *
 * Clone declined: a payload scan of all 398 `.bin` images under out/binaries for
 * this 0x11C-byte span found it only at payload offset 0x10C of this target's
 * own binary; the nearest family bodies (0x801F3740 in emi/world03/area141/13 and
 * 0x801F3920 in emi/world00/area032/13) differ in frame, position words,
 * countdown record, or the effect call, so they are shape evidence only, not
 * clone sources.
 *
 * Data declined: analysis data-candidates reports no candidate for this target;
 * the span opens with a pointer-cell load and a stack frame and closes with
 * `jr $ra`, so it is a complete function, not an `asm` data misclassification.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepTintRearmFloor(
    void) {
  u8* work;
  u8* cell;

  if (*(s8*)(D_1F800044 + 0x5D) != -0x80) {
    *(s8*)(D_1F800044 + 0x5D) -= 2;
  }
  if (*(s8*)(D_1F800044 + 0x5E) != -0x80) {
    *(s8*)(D_1F800044 + 0x5E) -= 2;
  }
  if (*(s8*)(D_1F800044 + 0x5F) != -0x80) {
    *(s8*)(D_1F800044 + 0x5F) -= 2;
  }
  work = D_1F800044;
  *(u32*)(work + 0x40) += 0x800;
  *(u32*)(work + 0x44) += 0x800;
  if ((*(u32*)(work + 0x5C) & 0xFFFFFF00u) == 0x80808000u) {
    func_80196670(workRecordCursorState[0x93]);
    D_1F800044[0x00] |= 0x40;
    D_1F800044[0x04] = 0;
  } else {
    cell = workRecordCursorState;
    *(u16*)(cell + 0x7E) -= 2;
  }
}
