#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell shared by every handler of the overlay.
 * The original re-reads it after each store group, so each group takes its
 * own load instead of a hoisted pointer. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared camera coordinate words of the main executable, outside this overlay
 * payload; Splat binds them through this target's generated undefined-syms
 * map. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* Route-entry lookup tables of this overlay payload. D_801F58AC and
 * D_801F58AD are byte tables read at the doubled halfword index, and
 * D_801F58A0 is the halfword base subtracted from the computed half-depth. */
extern u8 D_801F58A0[]; /* @source 0x801F58A0 @kind data */
extern u8 D_801F58AC[]; /* @source 0x801F58AC @kind data */
extern u8 D_801F58AD[]; /* @source 0x801F58AD @kind data */

/* Fixed-point vector-length helper of the main executable: returns a signed
 * halfword distance for the packed coordinate pair. */
/* @source 0x8015477C */
extern s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */

/* Overlay draw routine of this target at 0x801F40F0. */
void renderAxisSplitScaled(void);

/* @source 0x801F3C2C
 * @behavior Byte-2 state handler entry 0 of the five-entry handler table based
 *           at 0x801F588C, the table the overlay dispatcher at 0x801F3BE8
 *           indexes by the record byte at offset 0x02. It loads the work record
 *           through the scratchpad cell 0x1F800044 and keeps the route
 *           halfword at 0x3A and the cell index halfword at 0x36, storing into
 *           the record route byte at 0x08 the test (old 0x3A == 0) and doubling
 *           the index. It then reloads the record, writes the two bytes at
 *           D_801F58AC[index] and D_801F58AD[index] into the record halfwords
 *           0x36 and 0x3A, and calls sampleMapHeight over the record words at
 *           0x34 and 0x38. From the sign-extended halfword answer it reloads
 *           the record, stores zero into the halfword at 0x30, increments byte
 *           2, and stores (-answer) / 2 minus the unsigned halfword
 *           D_801F58A0[index] into the record halfword at 0x3E. A third record
 *           reload feeds the camera gate: with route byte 8 non-zero it compares
 *           sharedPositionYState against the cell centre of halfword 0x3A and then checks
 *           the 0x10000 window of halfword 0x36 against sharedPositionXState, while with
 *           route byte 8 zero it compares sharedPositionXState against the cell centre of
 *           0x36 and then the window of 0x3A against sharedPositionYState. Inside that
 *           window the handler stores 0xC0 into the record halfword at 0x30
 *           and 3 into record byte 2, selecting the next handler entry; every
 *           path ends by calling renderAxisSplitScaled and restoring the
 *           0x18-byte frame, which keeps ra at 0x14 and s0 at 0x10.
 *
 * Name evidence: the handler is entry 0 of the byte-2 state table the exact
 * dispatcher at 0x801F3BE8 indexes, and its neighbours at 0x801F3DE8,
 * 0x801F3F28, 0x801F3F84 and 0x801F4080 are the camera-window advance and
 * route-bar draw states of the same table. The route byte at 0x08 is the
 * axis selector documented by the same table's draw routine at 0x801F40F0,
 * which names the geometry the route bar, and the lookup tables at 0x801F58AC
 * and 0x801F58A0 supply the next record cell coordinates and depth term, so
 * this body advances the record route cell from those tables before drawing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRouteCellAdvance(void) {
  u8* record;
  u8* work;
  s16 oldAxis;
  s32 offset;
  s16 answer;
  s32 half;
  s32 value;
  s32 base;
  s32 limit;

  record = scratchpadWorkPointer;
  oldAxis = *(s16*)(record + 0x3A);
  record[8] = (u8)(oldAxis == 0);
  offset = (*(s16*)(record + 0x36)) << 1;

  {
    u8* rec;

    rec = scratchpadWorkPointer;
    *(u16*)(rec + 0x36) = D_801F58AC[offset];
    *(u16*)(rec + 0x3A) = D_801F58AD[offset];
    answer = sampleMapHeight(*(u32*)(rec + 0x34), *(u32*)(rec + 0x38));
  }

  {
    u8* rec;

    rec = scratchpadWorkPointer;
    half = *(u16*)(D_801F58A0 + offset);
    *(u16*)(rec + 0x30) = 0;
    rec[2] = (u8)(rec[2] + 1);
    work = scratchpadWorkPointer;
    *(s16*)(rec + 0x3E) =
        (s16)((-(s32)answer) / 2 - half);
  }

  if (work[8] != 0) {
    s32 d;

    d = sharedPositionYState - (((FIELD_REF(s16, work, 0x3A) + 1) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto draw;
    }
    limit = 0x10000;
    value = FIELD_REF(s16, work, 0x36);
    base = sharedPositionXState;
  } else {
    s32 d;

    d = sharedPositionXState - (((FIELD_REF(s16, work, 0x36) + 1) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto draw;
    }
    limit = 0x10000;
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
        goto draw;
      }
    }
  }
  FIELD_REF(u16, work, 0x30) = 0xC0;
  work[2] = 3;

draw:
  renderAxisSplitScaled();
}
