#include "bof3/bof3.h"

/* Pointer cell of the shared record whose halfword at +0x0A is stepped at the
 * end of the work-position family. */
extern u8 *workCounterRecordState; /* @source 0x80148210 @kind data */

/* Scratchpad work-object pointer cell holding the two row-code words. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind bss */

/* Shared three-argument overlay helper of the main executable. */
/* @source 0x80155038 */
extern void func_80155038(s32 x, s32 y, u32 size);

/* Shared map probe of the main executable. */
/* @source 0x80166CB0 */
extern s32 readMapCellCode(s16 col, s16 row);

/* Shared cue queue of the main executable. */
/* @source 0x801A4BC0 */
extern void func_801A4BC0(s32 x, s32 y, u32 size);

/* Shared front-end arming helper of the main executable: it takes the work
 * record and the level byte to arm it with. */
/* @source 0x801ABBA8 */
extern void armFrontendRecord(u8 *record, u8 level);

/* @source 0x801F3A14
 * @behavior Advances the two-row work-cell window by one column. It takes the
 *           two projected position words, converts each to a signed sixteen-bit
 *           cell coordinate with an arithmetic shift right by sixteen, runs
 *           func_80155038 with size 0 at the cell and queues a shared cue
 *           through func_801A4BC0 with work byte +0x18, then repeats both calls
 *           one row up with work byte +0x1C. It steps the column up by 2,
 *           shifts both work row-code words right by eight, runs func_80155038
 *           with size 0x10 at the new column and row, ORs the map code
 *           answered by readMapCellCode masked to eight bits shifted left by
 *           eight into work word +0x18 and queues a size-0x11 cue; it then
 *           steps the row up by 1 and repeats the size-0x10 helper, ORs the
 *           next probed map code shifted left by eight into work word +0x1C
 *           and queues the second size-0x11 cue. Finally it writes 3 into work
 *           byte 8, arms the shared record published at 0x80148210 with level 3
 *           through armFrontendRecord and stores 2 into that record byte 7. Takes
 *           two position word arguments, returns nothing and keeps a 0x20-byte
 *           frame saving $ra, $s0, $s1 and $s2. The span
 *           0x801F3A14-0x801F3B9F is one complete function of 0x18C bytes with
 *           its own prologue and one jr ra epilogue, so it is neither data nor
 *           a fragment; an exact scan of all 398 payloads under out/binaries
 *           found only its own bytes and a masked-jal scan found no
 *           relocation-different twin, so clone is ineligible. The exact
 *           neighbour lifts stateModeWorkPosition and stateWorkPositionAdvance
 *           supply its two signed position-word arguments, and the exact
 *           neighbour lift probeLeftColumnCodes supplied the map-probe
 *           accumulation and record-arm tail. The word roles came from the
 *           shared work-record step family.
 * @status partial
 * @match 94.95
 * @residual live audit 94/99 instructions, 396 -> 388 bytes, first difference
 *           at offset 0x0008: the original copies both incoming arguments into
 *           $s0/$s1 before the two arithmetic shifts while this build shifts the
 *           incoming argument registers directly. Measured clean-C shapes of the
 *           signed local, explicit-cast, parameter-mutation and copy forms all
 *           kept that same two-instruction prologue delta; the two missing
 *           copies are the retained residual.
 */
void advanceWorkCellColumn(s32 arg0, s32 arg1) {
  s16 x;
  s16 y;

  x = arg0 >> 16;
  y = arg1 >> 16;
  func_80155038(x, y, 0);
  func_801A4BC0(x, y, D_1F800044[0x18]);
  func_80155038(x, y + 1, 0);
  func_801A4BC0(x, y + 1, D_1F800044[0x1C]);
  x += 2;
  FIELD_REF(s32, D_1F800044, 0x18) >>= 8;
  FIELD_REF(s32, D_1F800044, 0x1C) >>= 8;
  func_80155038(x, y, 0x10);
  FIELD_REF(u32, D_1F800044, 0x18) |=
      (readMapCellCode(x, y) & 0xFF) << 8;
  func_801A4BC0(x, y, 0x11);
  y += 1;
  func_80155038(x, y, 0x10);
  FIELD_REF(u32, D_1F800044, 0x1C) |=
      (readMapCellCode(x, y) & 0xFF) << 8;
  func_801A4BC0(x, y, 0x11);
  D_1F800044[8] = 3;
  armFrontendRecord(workCounterRecordState, 3);
  workCounterRecordState[7] = 2;
}
