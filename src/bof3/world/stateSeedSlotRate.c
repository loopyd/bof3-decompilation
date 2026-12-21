#include "bof3/bof3.h"

/* Scratchpad byte the derived slot index is published into. The original
 * materialises the absolute address with one lui plus addiu of the symbol's
 * low half and re-reads that byte for each entry access, so the cell keeps its
 * own symbol here. */
extern u8 publishedSlotIndexState; /* @source 0x1F800001 @kind data */

/* Pointer cell of the published 0x98-byte work record of the resident
 * round-robin table at 0x80147A58. The distance between the two divided by the
 * 0x98-byte stride is the record's slot index, which is the scale the exact
 * sibling decrementUnlessPublishedSlot at 0x801F3790 already proves with the
 * same unsigned 0x286BCA1B multiply and three-bit shift.
 * @source 0x80146884 @kind data
 */
extern u8* workRecordCursorState; /* @source 0x80146884 */

/* Base of the shared 0x98-byte work-record table the slot index is derived
 * against.
 * @source 0x80147A58 @kind table
 */
extern u8 selectedWorkRecordTable[]; /* @source 0x80147A58 */

/* Sixteen-byte slot entry table based at 0x80147CB9: the selected row holds
 * the cleared byte at +0, the signed step byte at +1 and the frame budget
 * word at +0x0B. Declared as an array of sixteen-byte rows so the base stays
 * in the symbol displacement of each access and the signed load keeps its
 * signed type through a cast at the site.
 * @source 0x80147CB9 @kind table
 */
extern u8 D_80147CB9[][16];

/* Pointer cell of the shared work record whose byte 0 takes the flag bit this
 * handler sets.
 * @source 0x80148210 @kind data
 */
extern u8* workCounterRecordState; /* @source 0x80148210 */

/* @source 0x801F3CE4
 * @behavior Second entry of the overlay code-pointer run at 0x801F5C20, which
 *           holds this address at the word 0x801F5C24. It derives the slot
 *           index of the work record published through the pointer cell
 *           0x80146884 against the 0x98-byte table at 0x80147A58 (the pointer
 *           distance scaled by the modular inverse of 19 and shifted right
 *           three), publishes that index into the scratchpad byte 0x1F800001,
 *           and seeds the 16-byte entry that index selects in the table based
 *           at 0x80147CB9: byte +0 is cleared, byte +1 is set to 0x10 and the
 *           word at +0x0B takes 0x200 divided by that signed byte, that is
 *           0x20. Finally it sets bit 3 of byte 0 of the shared record
 *           published through the pointer cell 0x80148210. The published
 *           index is re-read from the scratchpad for each of the three
 *           following entry accesses, because the original writes the entry
 *           through a byte pointer that may alias the scratchpad cell. The
 *           0x200 dividend is the frame budget the paired handler
 *           stateMotionReleaseConsume consumes two units of, and the divisor
 *           is the per-slot byte the same handler seeds. Takes no arguments,
 *           calls nothing and returns nothing.
 *
 * Shape note: the signed division by the entry byte keeps the original
 * assembler-expanded trap sequence (break 7 on a zero divisor and break 6 on
 * the overflow case), which this object's own flag override restores with the
 * assembler expand-div option, the same profile the division expansions of
 * battle/03 carry.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedSlotRate(void) {
  u8* slot;
  u8* record;
  s32 index;
  s32 step;

  slot = &publishedSlotIndexState;
  index =
      (s32)((((u32)((u8*)workRecordCursorState - (u8*)selectedWorkRecordTable)) * 0x286BCA1Bu)) >> 3;
  *slot = (u8)index;
  D_80147CB9[(u8)index][1] = 0x10;
  D_80147CB9[*slot][0] = 0;
  step = (s8)D_80147CB9[*slot][1];
  record = workCounterRecordState;
  *(s32*)(D_80147CB9[*slot] + 0x0B) = 0x200 / step;
  record[0] |= 8;
}
