#include "bof3/bof3.h"

/* Shared work-record pointer cell of the scratchpad. The original
 * re-materialises the cell address and reloads the pointer once per access
 * group, so the fixed-address cell keeps its own loads. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Per-index seed tables of this overlay's own data run based at 0x801F35A0.
 * Each base is a D_<ADDRESS> name, so the generated undefined-syms map binds
 * it and no target-map row is needed. The bytes at 0x801F35C0 and 0x801F35C1
 * are the two halves of one two-byte row entry; 0x801F35A0 and 0x801F35B0 are
 * the halfword runs read into the record halfwords 0x3E and 0x2E, and
 * 0x801F35D0 is the byte run read into the record halfword 0x32. */
extern u8 D_801F35C0[];  /* @source 0x801F35C0 @kind data */
extern u8 D_801F35C1[];  /* @source 0x801F35C1 @kind data */
extern u16 D_801F35A0[]; /* @source 0x801F35A0 @kind data */
extern u16 D_801F35B0[]; /* @source 0x801F35B0 @kind data */
extern u8 D_801F35D0[];  /* @source 0x801F35D0 @kind data */

/* Shared camera coordinate words of the main executable, projected by the
 * world overlays. Both lie outside this overlay's payload and are
 * D_<ADDRESS> names, so the generated undefined-syms map binds them and no
 * target-map row is needed. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* Renderer of the work record, called on every path of this state handler; its
 * name is this target's own map row for the span at 0x801F313C. */
extern void drawLayeredTexturedQuad(s32 mode);

/* @source 0x801F2C48
 * @behavior Byte-2 state handler at entry 0 of this overlay's five-entry local
 *           handler table based at 0x801F358C, which the dispatcher at
 *           0x801F2C04 indexes with the work record byte at +2; the record is
 *           published at the scratchpad pointer cell 0x1F800044 and no jal in
 *           the payload reaches this span. It first records whether the signed
 *           halfword at 0x3A of that record was zero into byte 0x08 and takes
 *           the signed halfword at 0x36 as the index for this overlay's own
 *           seed tables: the byte at 0x801F35C0 at twice that index goes into
 *           the halfword at 0x36, the byte at 0x801F35C1 at twice that index
 *           into the halfword at 0x3A, the unsigned halfword at 0x801F35A0 at
 *           that index into the halfword at 0x3E, the unsigned halfword at
 *           0x801F35B0 at that index into the halfword at 0x2E and the byte at
 *           0x801F35D0 at that index into the halfword at 0x32. It clears the
 *           halfword at 0x30 and increments the state byte at 0x02 so the next
 *           dispatch takes entry 1 of the same table, then re-reads the route
 *           byte at 0x08: when it is non-zero the window test takes the shared
 *           camera word 0x80145EC8 against the cell centre ((halfword at 0x3A
 *           plus 1) << 16) or 0x8000 and keeps 0x80145EC4 with the halfword at
 *           0x36 as the shared tail operands, and when it is zero it takes
 *           0x80145EC4 against the centre of the halfword at 0x36 and keeps
 *           0x80145EC8 with the halfword at 0x3A instead. When that first
 *           distance is no further than 0x8000 and the kept camera word lies no
 *           further than 0x10000 from the halfword's own cell start
 *           (halfword << 16) or from the next cell start ((halfword + 1) <<
 *           16), it stamps 0x80 into the record halfword at 0x30 and 3 into the
 *           state byte at 0x02. Every path finishes by calling the overlay
 *           renderer drawLayeredTexturedQuad at 0x801F313C with mode 0. Takes no
 *           arguments and returns nothing; the 0x18-byte frame keeps $ra at
 *           0x10.
 *
 *           Shape evidence: a little-endian word compare of this 0x1AC span
 *           against the 398 payloads under out/binaries matched only this
 *           payload's own span, so clone was declined. The exact lift at
 *           0x801F3490 of World04/Area17413 (source stateTablesStampInside.c)
 *           is the same 428-byte, 107-instruction span and differs in 16
 *           words only: the four table bases, the doubled-index register
 *           exchange its extra word-table scaling causes, its u32 table stored
 *           at 0x20 in the slot this span stores halfword 0x2E, the closing
 *           store's offset (0x32 here, 0x2E there), the callee address and the
 *           mode argument. That twin is relocation-different and not clone
 *           proof; it supplied this statement order, which the payload words
 *           of this span confirmed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateTablesStampInside(
    void) {
  u8* work;
  u8 stampValue;
  u8* gate;
  s32 index;
  s32 route;
  s32 value;
  s32 base;
  s32 limit;

  route = FIELD_REF(s16, D_1F800044, 0x3A) == 0;
  index = FIELD_REF(s16, D_1F800044, 0x36);
  FIELD_REF(u8, D_1F800044, 0x08) = route;

  work = D_1F800044;
  FIELD_REF(u16, work, 0x36) = D_801F35C0[index * 2];
  FIELD_REF(u16, work, 0x3A) = D_801F35C1[index * 2];
  FIELD_REF(u16, work, 0x3E) = D_801F35A0[index];
  FIELD_REF(u16, work, 0x2E) = D_801F35B0[index];
  stampValue = D_801F35D0[index];
  ++FIELD_REF(u8, work, 0x02);
  gate = D_1F800044;
  FIELD_REF(u16, work, 0x30) = 0;
  FIELD_REF(u16, work, 0x32) = stampValue;

  if (FIELD_REF(u8, gate, 0x08) != 0) {
    s32 diff;

    diff = sharedPositionYState - (((FIELD_REF(s16, gate, 0x3A) + 1) << 16) | 0x8000);
    /* The integer intrinsic keeps the sign branch and its empty delay slot
     * together; the shared tail uses ordinary branch-based absolute values. */
    diff = __builtin_abs(diff);
    if (diff > 0x8000) {
      goto draw;
    }
    limit = 0x10000;
    value = FIELD_REF(s16, gate, 0x36);
    base = sharedPositionXState;
  } else {
    s32 diff;

    diff = sharedPositionXState - (((FIELD_REF(s16, gate, 0x36) + 1) << 16) | 0x8000);
    /* The integer intrinsic keeps the sign branch and its empty delay slot
     * together; the shared tail uses ordinary branch-based absolute values. */
    diff = __builtin_abs(diff);
    if (diff > 0x8000) {
      goto draw;
    }
    limit = 0x10000;
    value = FIELD_REF(s16, gate, 0x3A);
    base = sharedPositionYState;
  }

  {
    s32 diff;

    diff = base - (value << 16);
    if (diff < 0) {
      diff = -diff;
    }
    if (diff > limit) {
      diff = base - ((value + 1) << 16);
      if (diff < 0) {
        diff = -diff;
      }
      if (diff > limit) {
        goto draw;
      }
    }
  }

  FIELD_REF(u16, gate, 0x30) = 0x80;
  FIELD_REF(u8, gate, 0x02) = 3;

draw:
  drawLayeredTexturedQuad(0);
}
