#include "bof3/bof3.h"

/* Shared camera coordinate words of the main executable, published by the
 * front-end selectors and projected by the world overlays. Both lie outside
 * this overlay's payload; Splat binds them through this target's generated
 * undefined-syms map, so no target-map row is needed. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* @source 0x801F2FB0
 * @behavior Overlay step gate over the scratchpad work record at 0x1F800044,
 *           entry 3 of the five-entry local handler table based at 0x801F358C.
 *           Reads the record's route byte at +8 once: when it is non-zero the
 *           gate compares the shared camera word sharedPositionYState with the record's
 *           halfword at +0x3A, and when it is zero it compares sharedPositionXState with
 *           the record's halfword at +0x36 instead. Both comparisons build the
 *           cell centre (((halfword + 1) << 16) | 0x8000), take the absolute
 *           difference from the camera word and advance the record's step byte
 *           at +2 when that difference exceeds 0x20000. When the first check
 *           passes, the record halfword of the other axis (0x36 on the non-zero
 *           route, 0x3A on the zero route) and the matching camera word become
 *           the shared tail's operands: the step byte is advanced when the
 *           absolute difference from both the halfword's own cell start
 *           (halfword << 16) and the next cell's start ((halfword + 1) << 16)
 *           exceeds 0x20000. Takes no arguments, returns nothing and keeps no
 *           frame; the 0x20000 limit is materialised once, in a register the
 *           compiler keeps across all three guards, in the delay slot of the
 *           route test.
 *
 *           Shape evidence: a little-endian word compare of this 0xFC span
 *           against the 398 payloads under out/binaries matched only this
 *           payload's own span, so clone was declined. The leaf body at
 *           0x801F3F84 of World04/Area17013 differs from this span in one word
 *           only, its internal absolute jump target, which shifts by exactly
 *           the 0xFD4 span delta, so the two are one body and that exact lift
 *           proved this statement order in this target's own constants; the
 *           drawn sibling at 0x801F3E04 of World03/Area13913 is the same body
 *           with a frame and a draw call appended. Both are relocation-
 *           different near-identical siblings and not clone proof.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceRecordCoordinateWindow(
    void) {
  u8* work;
  s32 value;
  s32 base;
  s32 limit;

  /* Reuse the consumed cell address for its loaded record pointer. Keeping
   * this real address-to-record chain preserves the original register web. */
  work = SPAD_ADDR(u8, 0x44u);
  work = *(u8**)work;
  limit = 0x20000;

  if (work[8] != 0) {
    s32 d;

    d = sharedPositionYState - (((FIELD_REF(s16, work, 0x3A) + 1) << 16) | 0x8000);
    if (d < 0) {
      d = -d;
    }
    d = d > limit;
    if (d) {
      goto advance;
    }
    value = FIELD_REF(s16, work, 0x36);
    base = sharedPositionXState;
  } else {
    s32 d;

    d = sharedPositionXState - (((FIELD_REF(s16, work, 0x36) + 1) << 16) | 0x8000);
    if (d < 0) {
      d = -d;
    }
    d = d > limit;
    if (d) {
      goto advance;
    }
    value = FIELD_REF(s16, work, 0x3A);
    base = sharedPositionYState;
  }

  {
    s32 d;

    d = base - (value << 16);
    if (d < 0) {
      d = -d;
    }
    d = d > limit;
    if (d) {
      d = base - ((value + 1) << 16);
      if (d < 0) {
        d = -d;
      }
      d = d > limit;
      if (d) {
advance:
        work[2]++;
      }
    }
  }
}
