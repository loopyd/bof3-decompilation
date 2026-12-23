#include "bof3/bof3.h"

/* Shared camera coordinate words of the main executable, published by the
 * front-end selectors and projected by the world overlays. Both lie outside
 * this overlay's payload; Splat binds them through this target's generated
 * undefined-syms map, so no target-map row is needed. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* @source 0x801F2F5C
 * @behavior Overlay step gate over the scratchpad work record published at the
 *           pointer cell 0x1F800044, reached as word 3 of the five-word handler
 *           run based at 0x801F3F5C, whose other words are 0x801F2CA0,
 *           0x801F2E1C, 0x801F2F00 and 0x801F3000: the overlay dispatcher at
 *           0x801F2C5C calls the word the record state byte at offset 0x02
 *           selects, so no jal names this address. The gate takes the record
 *           halfword at 0x36 as a cell index, builds that cell's centre
 *           (((halfword + 1) << 16) | 0x8000), and advances the record state
 *           byte at 0x02 when its absolute difference from the shared camera
 *           word sharedPositionXState exceeds 0x20000; only when that check passes does
 *           it read the record halfword at 0x3A and the matching camera word
 *           sharedPositionYState, advancing the same byte when the absolute difference
 *           from both that halfword's own cell start (halfword << 16) and the
 *           next cell's start ((halfword + 1) << 16) exceeds 0x20000. Unlike
 *           the family members named below it carries no route-byte dispatch:
 *           the 0x36 axis is always tried against sharedPositionXState first and the
 *           0x3A axis against sharedPositionYState in the tail. Takes no arguments,
 *           returns nothing, calls nothing and keeps no frame; the cell is
 *           loaded once and that one base serves the halfword reads and the
 *           byte store.
 *
 *           Shape evidence: this 0xA4 span was compared with the exact bodies
 *           of advanceWorkByte2WhenCameraOutsideRecordCoordinateWindowWorld04Area16913_801F2F68
 *           (0x110 bytes), advanceWorkByte2WhenCameraOutsideRecordCoordinateWindowWorld03Area14813_801F3020
 *           (0x110) and advanceWorkByte2WhenCameraOutsideRecordCoordinateWindowWorld04Area17013_801F3F84
 *           (0xFC), which are byte-different in more than relocations (their
 *           route-byte test at record offset 0x08 selects which axis and
 *           camera word lead, and area169 ends in its own payload draw call),
 *           so none of them is a clone of this span. This body transcribes
 *           their zero-route arm: the same statement order, abs() expansion,
 *           cell-centre operand form and offset-local spelling, with this
 *           span's own halfword offsets and no dispatch or tail call.
 *           The first magnitude widens before negation so INT_MIN cannot
 *           overflow. Narrowing to s32 preserves the target's negative result
 *           for 0x80000000, as do the unsigned negations in the tail.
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

  {
    s32 d;

    d = (s32)((u32)sharedPositionXState -
              ((((u32)FIELD_REF(s16, work, 0x36) + 1u) << 16) | 0x8000u));
    d = (s32)(d < 0 ? -(s64)d : (s64)d);
    d = d > limit;
    if (d) {
      goto advance;
    }
    value = FIELD_REF(s16, work, 0x3A);
    base = sharedPositionYState;
  }

  {
    s32 d;

    d = (s32)((u32)base - ((u32)value << 16));
    if (d < 0) {
      d = (s32)(0u - (u32)d);
    }
    d = d > limit;
    if (d) {
      d = (s32)((u32)base - (((u32)value + 1u) << 16));
      if (d < 0) {
        d = (s32)(0u - (u32)d);
      }
      d = d > limit;
      if (d) {
advance:
        work[2]++;
      }
    }
  }
}
