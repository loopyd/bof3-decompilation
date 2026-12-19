#include "bof3/bof3.h"

/* Shared front-end mode byte of the main executable: the dispatcher exported
 * from 0x801F3F34 stores 2 here and tests it back, and this step treats the
 * value 5 as the arm that only steps the shared record halfword back.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Pointer cell of the shared record whose halfword at +0x0A the mode-5 arm
 * steps back by 2; the exact neighbour lift projectCueCellsProgress reads the
 * same cell at the same offset. */
extern u8 *workCounterRecordState; /* @source 0x80148210 @kind data */

/* Scratchpad work-object pointer cell. The original loads the cell afresh at
 * every access group, so it keeps the named scratchpad cell rather than a
 * live pointer local. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind bss */

/* Shared three-argument overlay helper of the main executable, declared wide
 * here because the original passes the untruncated cell coordinate and never
 * converts it at the call site. */
/* @source 0x80155038 */
extern void func_80155038(s32 x, s32 y, u32 size);

/* Shared map probe of the main executable: it answers the code byte of the
 * cell it is given as a column and a row. */
/* @source 0x80166CB0 */
extern s32 readMapCellCode(s16 col, s16 row);

/* Shared cue queue of the main executable. */
/* @source 0x801A4BC0 */
extern void func_801A4BC0(s32 x, s32 y, u32 size);

/* @source 0x801F3280
 * @behavior When the shared front-end mode byte 0x80143BB0 reads 5 it only
 *           subtracts 2 from the shared record halfword at 0x80148210 + 0x0A
 *           and returns. Otherwise it loads the scratchpad work object from
 *           cell 0x1F800044, derives the cell column from work word 0x34 and
 *           the row from work word 0x38 by subtracting 0x8000 from each and
 *           shifting right by sixteen, clears the two work words at +0x18
 *           and +0x1C, and walks an unsigned byte index while it is below 2:
 *           for each index it runs func_80155038 with size 0x10 at the row
 *           and at the next row, runs the shared map probe readMapCellCode on
 *           the same two cells, ORs each probed byte masked to eight bits
 *           into work word +0x18 for the first row and work word +0x1C for
 *           the next row at bit offset index times eight, and queues a
 *           size-0x11 shared cue through func_801A4BC0 at each cell. The
 *           column passed to the map probe is converted to signed sixteen bits
 *           while the cue and helper calls keep the wide coordinate. Takes no
 *           arguments, returns nothing, and its 0x38-byte frame saves $ra,
 *           $fp and $s0 through $s7. The span 0x801F3280-0x801F3413 is one
 *           complete function of 0x194 bytes with its own prologue and one
 *           jr ra epilogue, so it is neither data nor a fragment; an exact
 *           scan of all 398 payloads under out/binaries found only its own
 *           bytes and a masked-jal scan found no relocation-different twin,
 *           so clone is ineligible. The exact neighbour lift
 *           probeLeftColumnCodes supplied the work-word accumulation and cue
 *           spelling of this map-cell family.
 * @status exact
 * @match 100.00
 * @residual none
 */
void probeWorkCellGrid(void) {
  s32 *work;
  s16 x;
  s16 y;
  s32 wideX;
  u8 i;

  if (D_80143BB0 == 5) {
    FIELD_REF(u16, workCounterRecordState, 0x0A) -= 2;
    return;
  }
  work = (s32 *)D_1F800044;
  wideX = (work[0xD] - 0x8000) >> 16;
  x = wideX;
  y = (work[0xE] - 0x8000) >> 16;
  work[6] = 0;
  work[7] = 0;
  i = 0u;
  do {
    func_80155038(x + i, y, 0x10);
    FIELD_REF(u32, D_1F800044, 0x18) |=
        (readMapCellCode((s16)(wideX + i), (s16)y) & 0xFF) << (i * 8);
    func_801A4BC0(x + i, y, 0x11);
    func_80155038(x + i, y + 1, 0x10);
    FIELD_REF(u32, D_1F800044, 0x1C) |=
        (readMapCellCode((s16)(wideX + i), (s16)(y + 1)) & 0xFF) << (i * 8);
    func_801A4BC0(x + i, y + 1, 0x11);
    i += 1u;
  } while (i < 2u);
}
