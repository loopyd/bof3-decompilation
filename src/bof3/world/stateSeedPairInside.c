#include "bof3/bof3.h"

extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind data */

/* Byte pair seed table of this overlay's own data run at 0x801F3938. The
 * bytes at 0x801F3938 and 0x801F3939 are the two halves of one two-byte seed
 * entry, indexed by twice the record halfword at offset 0x36. */
extern u8 D_801F3938[]; /* @source 0x801F3938 @kind data */
extern u8 D_801F3939[]; /* @source 0x801F3939 @kind data */

/* Shared camera coordinate words of the main executable. Both lie outside
 * this overlay's payload and are bound by their generated D_ names. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* @source 0x801F3484
 * @behavior Byte-2 state handler entry 0 of the five-word local handler table
 *           based at 0x801F3924, the table the dispatcher at 0x801F3440
 *           indexes with the work record state byte at offset 0x02. Reads the
 *           work record published at scratchpad pointer cell 0x1F800044 and
 *           records whether the signed halfword at offset 0x3A was zero into
 *           the byte at offset 0x08, then seeds the record's halfword at 0x36
 *           from byte table 0x801F3938 at twice the signed halfword originally
 *           at 0x36 and the halfword at 0x3A from the sibling byte table
 *           0x801F3939 at that same doubled index. It increments the state
 *           byte at offset 0x02 and clears the halfword at offset 0x30. It
 *           then reads the route byte at 0x08 again: when it is non-zero the
 *           window test takes shared camera word sharedPositionYState against the cell
 *           centre of the halfword at 0x3A, and when it is zero it takes
 *           sharedPositionXState against the centre of the halfword at 0x36, the centre
 *           being (((halfword - 2) << 16) | 0x8000). When that first distance
 *           is no further than 0x8000, the other axis halfword (0x36 on the
 *           non-zero route, 0x3A on the zero route) and its matching camera
 *           word measure the absolute difference from the halfword's own cell
 *           start (halfword << 16) and, if needed, the next cell start
 *           ((halfword + 1) << 16) against 0x10000. While either stays within
 *           that bound it stores 0x100 into the record halfword at offset 0x30
 *           and 3 into the state byte at offset 0x02, selecting entry 3 at
 *           0x801F3760 of the same handler table. Takes no arguments, calls
 *           nothing and returns nothing; the 0x18-byte frame keeps $ra at
 *           0x10 and the cell is reloaded for each access group.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedPairInside(void) {
  u8* work;
  u8* gate;
  s32 index;
  s32 route;
  s32 value;
  u16 halfword3a;
  s32 base;
  s32 limit;

  route = FIELD_REF(s16, scratchpadWorkRecord, 0x3A) == 0;
  index = FIELD_REF(s16, scratchpadWorkRecord, 0x36);
  FIELD_REF(u8, scratchpadWorkRecord, 0x08) = route;

  work = scratchpadWorkRecord;
  FIELD_REF(u16, work, 0x36) = D_801F3938[index * 2];
  halfword3a = D_801F3939[index * 2];
  ++FIELD_REF(u8, work, 0x02);
  gate = SPAD_ADDR(u8, 0x44u);
  gate = *(u8**)gate;
  FIELD_REF(u16, work, 0x30) = 0;
  FIELD_REF(u16, work, 0x3A) = halfword3a;

  if (FIELD_REF(u8, gate, 0x08) != 0) {
    s32 d;

    d = sharedPositionYState - (((FIELD_REF(s16, gate, 0x3A) - 2) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto done;
    }
    limit = 0x10000;
    value = FIELD_REF(s16, gate, 0x36);
    base = sharedPositionXState;
  } else {
    s32 d;

    d = sharedPositionXState - (((FIELD_REF(s16, gate, 0x36) - 2) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto done;
    }
    limit = 0x10000;
    value = FIELD_REF(s16, gate, 0x3A);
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
        goto done;
      }
    }
  }

  FIELD_REF(u16, gate, 0x30) = 0x100;
  FIELD_REF(u8, gate, 0x02) = 3;

done:
  return;
}
