#include "bof3/bof3.h"

#include <rand.h>

/* 0x801F2E74 - this overlay's per-record drawer for the 0x28-byte-stride work
 * table at 0x800E4800: it takes the record base pointer, arms the sprite draw
 * mode, seeds the cursor slot as a flat triangle and positions that triangle
 * from the record words at +0x18 and +0x1C with the jitter entry the record
 * byte at +0x04 selects, so its only argument is the base pointer the sweep
 * below already walks. */
void emitFlatTriangleRecord(u8* record); /* @source 0x801F2E74 */

/* @source 0x801F2FC4
 * @behavior Per-frame sweep of the 0x80 entries of the 0x28-byte-stride work
 *   table at 0x800E4800. It skips every entry whose lead byte is zero; for a
 *   live entry it adds the three step words at record +0x08/+0x0C/+0x10 to the
 *   position words at +0x18/+0x1C/+0x20, lowers the word at +0x10 by 0x40000,
 *   and when the word at +0x20 reads below -0x2000000 it clamps that word to
 *   -0x2000000 and negates the +0x10 word, so the entry bounces off that
 *   floor. It then lowers the byte at +0x03 by 2, stores the low three bits of
 *   rand() in the pattern byte at +0x04, decrements the counter byte at +0x02
 *   and clears the lead byte when that counter reaches zero, draws the entry
 *   through emitFlatTriangleRecord (0x801F2E74) with the record base pointer
 *   and sets its result to 1. It takes no arguments and returns 1 when at
 *   least one entry was live and 0 otherwise; its only in-payload caller is
 *   the step handler at 0x801F2DA4, whose jal at 0x801F2E00 tests the low byte
 *   of that result before it advances the state byte at 0x1F800044+1.
 *
 * Name evidence: 0x800E4800 is the work table this target's own reviewed init
 *   helper clearWorkTableEntries empties with the same 0x80-entry,
 *   0x28-byte stride, and clearWorkTableEntries records that this scan reads
 *   that lead byte as the entry live flag, so the name keeps that module
 *   vocabulary. The same-target sweep at 0x801F3368,
 *   stepVelocityBounceCountdowns, walks the 0x24-byte-stride table at
 *   0x800E5C00 with the same loop skeleton, the same -0x40000 step decrement
 *   and the same 0xFE000000 floor clamp, and the per-record drawer this body
 *   calls is the span at 0x801F2E74 that only its jal at 0x801F309C reaches.
 *   The counters and the two triples have no reviewed role beyond this
 *   arithmetic, so every field stays offset-anchored.
 *
 * Shape evidence: a payload scan over all 398 extracted binaries under
 *   out/binaries found this 288-byte body once, at file offset 0x3C4 of this
 *   target, so no byte-identical sibling exists anywhere and the clone lever
 *   is declined. A register-and-opcode signature scan found no other member
 *   within four words. The same-target sweep at 0x801F3368 carries the same
 *   statement order and supplied the operand forms, offset spelling and
 *   declaration style through its already-lifted source; the table base, the
 *   0x28 stride, the 0x80 count, the field offsets at +0x08/+0x0C/+0x10 and
 *   +0x18/+0x1C/+0x20, the counter bytes at +0x02/+0x03 and the rand() reseed
 *   of the +0x04 pattern byte all come from this span's own bytes.
 *
 *   The walk keeps one base pointer and byte offsets because the original
 *   reads every field from the 0x800E4800 entry base: its prologue
 *   materialises a second 0x800E4802 addend that loop.c derives for the
 *   counters and the word triples, and the words then sit at displacements
 *   0x06/0x0A/0x0E and 0x16/0x1A/0x1E from that derived base, exactly as this
 *   source produces. A struct view cannot reproduce them, because the s32
 *   members of a struct whose first two bytes are the counters align to 0x04.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stepWorkTableCountdowns(
    void) {
  u8* record;
  u16 i;
  s32 handled;

  handled = 0;
  record = PSX_PTR(u8, 0x800E4800u);
  i = 0u;
  do {
    if (record[0] != 0) {
      *(s32*)(record + 0x18) = *(s32*)(record + 0x18) + *(s32*)(record + 0x08);
      *(s32*)(record + 0x1c) = *(s32*)(record + 0x1c) + *(s32*)(record + 0x0c);
      *(s32*)(record + 0x20) = *(s32*)(record + 0x20) + *(s32*)(record + 0x10);
      *(s32*)(record + 0x10) = *(s32*)(record + 0x10) - 0x40000;
      if (*(s32*)(record + 0x20) < -0x2000000) {
        *(s32*)(record + 0x20) = -0x2000000;
        *(s32*)(record + 0x10) = -*(s32*)(record + 0x10);
      }
      record[3] = record[3] - 2;
      record[4] = rand() & 7;
      if (--record[2] == 0) {
        record[0] = 0;
      }
      emitFlatTriangleRecord(record);
      handled = 1;
    }
    record += 0x28;
    i += 1u;
  } while (i < 0x80u);

  return handled;
}
