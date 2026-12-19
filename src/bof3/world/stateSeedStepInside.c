#include "bof3/bof3.h"

/* Shared camera coordinate words of the main executable. Both lie outside this
 * overlay's payload and are bound through the generated undefined-syms map. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* Two-byte row of the work step row table at 0x801F3748. The original scales
 * the signed step selector in work halfword +0x36 by two and reads both bytes
 * of one row; each row byte becomes one work halfword. */
extern u8 D_801F3748[]; /* @source 0x801F3748 @kind data */
extern u8 D_801F3749[]; /* @source 0x801F3749 @kind data */

/* Scratchpad pointer cell holding the active work record. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* @source 0x801F345C
 * @behavior Byte-2 state handler entry 0 of the four-word local handler table
 *           based at 0x801F3738, the table the overlay dispatcher at 0x801F3418
 *           indexes by the work record state byte at offset 0x02 of the record
 *           published at the scratchpad pointer cell 0x1F800044. It records
 *           whether the signed halfword at offset 0x3A was zero into byte 0x08,
 *           then copies the two bytes of the row the signed halfword at 0x36
 *           selects from the payload-resident stride-2 row table at 0x801F3748
 *           into halfwords 0x36 and 0x3A, setting halfword 0x3E to -0x80.
 *           It then measures the camera window: shared camera word sharedPositionYState
 *           against the cell centre (((halfword 0x3A + 1) << 16) | 0x8000) and,
 *           when the absolute difference does not exceed 0x8000, shared camera
 *           word sharedPositionXState against the halfword 0x36 cell start (halfword <<
 *           16) and, when needed, the next cell start ((halfword + 1) << 16)
 *           against 0x10000. While either axis stays within that bound it
 *           stores -0x100 into record halfword 0x30 and increments the state
 *           byte at offset 0x02; otherwise it reloads the record pointer and
 *           stores 0 into halfword 0x30 with state 3, selecting entry 3 of the
 *           same table at 0x801F30D4. Takes no arguments and returns nothing,
 *           calls nothing and reserves no frame; the record pointer cell is
 *           loaded separately for the leading flag group, the row group and
 *           the off-window arm.
 *
 *           Name evidence: the handler is entry 0 of the table at 0x801F3738
 *           (its address is the word at 0x801F3738) and seeds the work record
 *           from the step row table before selecting state 1 in-window or
 *           state 3 out-of-window, the same row-seeding and camera-window role
 *           carried by the exact siblings stateSeedPairInside and
 *           stateSeedPoseInside. The area165 sibling at the same address is the
 *           shorter row-reset body queryRowResetFields, which shares only the
 *           leading flag and row-copy block (its span stops before the camera
 *           window check).
 *
 *           Shape evidence: the leading flag and row-copy block matches the
 *           exact sibling queryRowResetFields source, and the camera-window
 *           expression and statement order match the exact sibling
 *           statePairsTablesInside and stateAdvanceOnscreenStep bodies with
 *           this span's own camera-side axis and state values. A normalized scan
 *           of every payload under out/binaries finds this 0x10C-byte body only
 *           at its own offset, and a validated byte-identical and masked scan
 *           found no twin anywhere, so clone is declined and no other target
 *           supplies a byte-identical source.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedStepInside(
    void) {
  u8* work;
  u8* next;
  u8* failWork;
  s32 index;
  s32 value;
  s32 base;
  s32 limit;

  work = D_1F800044;
  work[8] = (FIELD_REF(s16, work, 0x3A) == 0);
  index = FIELD_REF(s16, work, 0x36);

  next = D_1F800044;
  FIELD_REF(u16, next, 0x36) = D_801F3748[index * 2];
  FIELD_REF(u16, next, 0x3A) = D_801F3749[index * 2];
  FIELD_REF(s16, next, 0x3E) = -0x80;

  {
    s32 d;

    limit = 0x10000;
    d = sharedPositionYState - (((FIELD_REF(s16, next, 0x3A) + 1) << 16) | 0x8000);
    d = __builtin_abs(d);
    if (d > 0x8000) {
      goto outside;
    }
  }
  value = FIELD_REF(s16, next, 0x36);
  base = sharedPositionXState;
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
        goto outside;
      }
    }
  }
  FIELD_REF(s16, next, 0x30) = -0x100;
  next[2]++;
  return;

outside:
  failWork = D_1F800044;
  FIELD_REF(u16, failWork, 0x30) = 0;
  failWork[2] = 3;
}
