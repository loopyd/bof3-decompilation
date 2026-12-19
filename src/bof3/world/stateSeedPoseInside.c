#include "bof3/bof3.h"

extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind data */

/* Per-index pose seed tables of this overlay's own data run at 0x801F38E0.
 * The bytes at 0x801F38E0 and 0x801F38E1 are the two halves of one two-byte
 * seed entry indexed by twice the record halfword at offset 0x36, and the
 * halfword table at 0x801F3900 is read at the same record index. */
extern u8 D_801F38E0[];  /* @source 0x801F38E0 @kind data */
extern u8 D_801F38E1[];  /* @source 0x801F38E1 @kind data */
extern u16 D_801F3900[]; /* @source 0x801F3900 @kind data */

/* Shared camera coordinate words of the main executable. Both lie outside
 * this overlay's payload and are bound by their generated D_ names. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* The overlay's record draw routine at 0x801F3108, claimed by this target. */
/* @source 0x801F3108 @kind function */
extern void renderRecordQuad(void);

/* @source 0x801F2C48
 * @behavior Byte-2 state handler entry 0 of the five-word local handler table
 *           based at 0x801F38CC, the table the dispatcher at 0x801F2C04
 *           indexes with the work record state byte at offset 0x02. Reads the
 *           work record published at scratchpad pointer cell 0x1F800044:
 *           stores bit 1 of the record unsigned halfword at 0x3A into byte
 *           0x0A and the complement of bit 0 of the record byte at 0x3A into
 *           byte 0x08, then seeds the record halfword at 0x36 from byte table
 *           0x801F38E0 at twice the signed halfword originally at 0x36, the
 *           halfword at 0x3A from sibling byte table 0x801F38E1 at that doubled
 *           index, and the halfword at 0x3E from halfword table 0x801F3900 at
 *           the plain index. It increments the state byte at offset 0x02,
 *           clears the halfword at offset 0x30, and reads the route byte at
 *           0x08 again: when it is non-zero the window test takes shared
 *           camera word sharedPositionYState against the cell centre of the halfword at
 *           0x3A, and when it is zero it takes sharedPositionXState against the centre of
 *           the halfword at 0x36, the centre being (((halfword + 1) << 16) |
 *           0x8000). When that first distance is no further than 0x8000, the
 *           other axis halfword and its matching camera word measure the
 *           absolute difference from the halfword's own cell start
 *           (halfword << 16) and, if needed, the next cell start
 *           ((halfword + 1) << 16) against 0x10000. While either stays within
 *           that bound it stores 0x100 into the record halfword at offset 0x30
 *           and 3 into the state byte at offset 0x02. Every path finishes by
 *           calling this overlay's record draw routine renderRecordQuad at
 *           0x801F3108. Takes no arguments and returns nothing; the 0x18-byte
 *           frame keeps $ra at 0x10 and the cell is reloaded for each access
 *           group.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedPoseInside(void) {
  u8* work;
  u8* gate;
  s32 index;
  u16 halfword3e;
  s32 value;
  s32 base;
  s32 limit;

  index = FIELD_REF(s16, scratchpadWorkRecord, 0x36);
  FIELD_REF(u8, scratchpadWorkRecord, 0x0A) =
      (FIELD_REF(u16, scratchpadWorkRecord, 0x3A) >> 1) & 1;
  FIELD_REF(u8, scratchpadWorkRecord, 0x08) =
      (FIELD_REF(u8, scratchpadWorkRecord, 0x3A) ^ 1) & 1;

  work = SPAD_ADDR(u8, 0x44u);
  work = *(u8**)work;
  FIELD_REF(u16, work, 0x36) = D_801F38E0[index * 2];
  FIELD_REF(u16, work, 0x3A) = D_801F38E1[index * 2];
  halfword3e = D_801F3900[index];
  ++FIELD_REF(u8, work, 0x02);
  gate = SPAD_ADDR(u8, 0x44u);
  gate = *(u8**)gate;
  FIELD_REF(u16, work, 0x30) = 0;
  FIELD_REF(u16, work, 0x3E) = halfword3e;

  if (FIELD_REF(u8, gate, 0x08) != 0) {
    s32 d;

    d = sharedPositionYState - (((FIELD_REF(s16, gate, 0x3A) + 1) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto draw;
    }
    limit = 0x10000;
    value = FIELD_REF(s16, gate, 0x36);
    base = sharedPositionXState;
  } else {
    s32 d;

    d = sharedPositionXState - (((FIELD_REF(s16, gate, 0x36) + 1) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto draw;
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
        goto draw;
      }
    }
  }

  FIELD_REF(u16, gate, 0x30) = 0x100;
  FIELD_REF(u8, gate, 0x02) = 3;

draw:
  renderRecordQuad();
}
