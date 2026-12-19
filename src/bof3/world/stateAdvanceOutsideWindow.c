#include "bof3/bof3.h"

/* Shared camera coordinate words of the main executable, published by the
 * front-end selectors and projected by the world overlays. Both lie outside
 * this overlay's payload and are bound by their generated D_ names. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* @source 0x801F3760
 * @behavior Byte-2 state handler entry 3 of the five-word local handler table
 *           based at 0x801F3924, the table the dispatcher at 0x801F3440
 *           indexes with the work record state byte at offset 0x02. Loads the
 *           work record published at scratchpad pointer cell 0x1F800044 once
 *           and reads its route byte at offset 0x08: when that byte is
 *           non-zero the gate compares the shared camera word sharedPositionYState with
 *           the record signed halfword at offset 0x3A, and when it is zero it
 *           compares sharedPositionXState with the signed halfword at offset 0x36
 *           instead. Both comparisons build the offset cell centre
 *           (((halfword - 2) << 16) | 0x8000), take the absolute difference
 *           from the camera word and increment the record state byte at offset
 *           0x02 when that difference exceeds 0x8000. Otherwise the record
 *           halfword of the other axis (0x36 on the non-zero route, 0x3A on
 *           the zero route) and the matching camera word become the shared
 *           tail operands: the state byte is incremented only when the
 *           absolute difference from both the halfword's own cell start
 *           (halfword << 16) and the next cell start ((halfword + 1) << 16)
 *           exceeds 0x20000. Takes no arguments, calls nothing and returns
 *           nothing; the function is frameless and its single record-pointer
 *           load serves the whole body.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceOutsideWindow(void) {
  u8* work;
  s32 value;
  s32 base;
  s32 limit;

  work = SPAD_ADDR(u8, 0x44u);
  work = *(u8**)work;
  if (work[8] != 0) {
    s32 d;

    d = sharedPositionYState - (((FIELD_REF(s16, work, 0x3A) - 2) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      work[2]++;
      return;
    }
    limit = 0x20000;
    value = FIELD_REF(s16, work, 0x36);
    base = sharedPositionXState;
  } else {
    s32 d;

    d = sharedPositionXState - (((FIELD_REF(s16, work, 0x36) - 2) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      work[2]++;
      return;
    }
    limit = 0x20000;
    value = FIELD_REF(s16, work, 0x3A);
    base = sharedPositionYState;
  }

  {
    s32 d;

    d = base - (value << 16);
    if (d < 0) {
      d = -d;
    }
    if (d > limit) {
      d = base - ((value + 1) << 16);
      if (d < 0) {
        d = -d;
      }
      if (d > limit) {
        work[2]++;
        return;
      }
    }
  }
}
