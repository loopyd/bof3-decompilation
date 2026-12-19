#include "bof3/bof3.h"

/* Pointer cell of the shared record whose halfword at +0x0A is stepped at the
 * end of the work-position family. */
extern u8 *workCounterRecordState; /* @source 0x80148210 @kind data */

/* Scratchpad work-object pointer cell holding the two row-code words. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind bss */

/* Position projector of this overlay: it answers one byte and writes the two
 * projected position words through the pointers it is given. */
/* @source 0x801F3980 */
extern u8 projectCueCellsProgress(s32 *x, s32 *y);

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

/* One projected position word, written whole by the projector at 0x801F3980.
 * Only its low halfword is read here; the high halfword is written and never
 * read by this step, so the word stays one scalar and the halfword is taken as
 * the second element of its halfword view. */
typedef s32 ProjectedWord;

/* @source 0x801F3414
 * @behavior Advances the two-row work-cell window by one row. It first runs the
 *           overlay position projector projectCueCellsProgress and returns
 *           without doing anything when its byte answer is zero. Otherwise it
 *           reads the high halfwords of the two projected words as the cell
 *           column and row, runs func_80155038 with size 0 at the current cell
 *           and queues a shared cue through func_801A4BC0 with the work byte at
 *           +0x18, then repeats both calls at the next column with the work
 *           byte at +0x19. It copies the second row-code word +0x1C into the
 *           first +0x18 and clears +0x1C, steps the row up by 2 and runs
 *           func_80155038 with size 0x10, ORs the map code answered by
 *           readMapCellCode masked to eight bits into work word +0x1C and
 *           queues a size-0x11 cue; it then steps the column up by 1 and
 *           repeats the size-0x10 helper, ORs the next probed map code shifted
 *           left by eight into work word +0x1C and queues the second size-0x11
 *           cue. Finally it writes 5 into work byte 8, arms the shared record
 *           published at 0x80148210 with level 5 through armFrontendRecord and
 *           stores 2 into that record byte 7. Takes no arguments, returns
 *           nothing and keeps a 0x20-byte frame with $ra. The span
 *           0x801F3414-0x801F359F is one complete function of 0x18C bytes with
 *           its own prologue and one jr ra epilogue, so it is neither data nor
 *           a fragment; an exact scan of all 398 payloads under out/binaries
 *           found only its own bytes and a masked-jal scan found no
 *           relocation-different twin, so clone is ineligible. The exact
 *           neighbour lift probeLeftColumnCodes supplied the projected-word
 *           halfword view, the map-probe accumulation and the record-arm tail.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceWorkCellRow(void) {
  ProjectedWord proj_x;
  ProjectedWord proj_y;

  if (projectCueCellsProgress(&proj_x, &proj_y)) {
    func_80155038(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1], 0);
    func_801A4BC0(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1], D_1F800044[0x18]);
    func_80155038(((s16 *)&proj_x)[1] + 1, ((s16 *)&proj_y)[1], 0);
    func_801A4BC0(((s16 *)&proj_x)[1] + 1, ((s16 *)&proj_y)[1], D_1F800044[0x19]);
    FIELD_REF(u32, D_1F800044, 0x18) = FIELD_REF(u32, D_1F800044, 0x1C);
    FIELD_REF(u32, D_1F800044, 0x1C) = 0;
    ((s16 *)&proj_y)[1] += 2;
    func_80155038(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1], 0x10);
    FIELD_REF(u32, D_1F800044, 0x1C) |=
        readMapCellCode(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1]) & 0xFF;
    func_801A4BC0(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1], 0x11);
    ((s16 *)&proj_x)[1] += 1;
    func_80155038(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1], 0x10);
    FIELD_REF(u32, D_1F800044, 0x1C) |=
        (readMapCellCode(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1]) & 0xFF) << 8;
    func_801A4BC0(((s16 *)&proj_x)[1], ((s16 *)&proj_y)[1], 0x11);
    D_1F800044[8] = 5;
    armFrontendRecord(workCounterRecordState, 5);
    workCounterRecordState[7] = 2;
  }
}
