#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell holding the work position words and the
 * two row-code words. The original reloads the cell for each access group. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind bss */

/* Shared three-argument overlay helper of the main executable, declared wide
 * here because the original passes the untruncated cell coordinates. */
/* @source 0x80155038 */
extern void func_80155038(s32 x, s32 y, u32 size);

/* Shared map probe of the main executable. */
/* @source 0x80166CB0 */
extern s32 readMapCellCode(s16 col, s16 row);

/* Shared cue queue of the main executable. */
/* @source 0x801A4BC0 */
extern void func_801A4BC0(s32 x, s32 y, u32 size);

/* @source 0x801F35A0
 * @behavior Runs only while the scratchpad work object position words 0x34
 *           and 0x38 equal the fixed pair 0x118000 and 0x298000. For that
 *           position it first walks an unsigned byte index while it is below
 *           2 and, for each index, queues the two old row cues: func_80155038
 *           with size 0 at column 0x11 + index and row 0x29, then
 *           func_801A4BC0 at that cell with the byte extracted from work word
 *           +0x18 at bit offset index times eight; then the same pair of calls
 *           at row 0x2A with the byte extracted from work word +0x1C at the
 *           same bit offset. It then clears work words +0x18 and +0x1C, stores
 *           0x78000 into work word +0x38, resets the index and walks it again
 *           while below 2: for each index it runs func_80155038 with size 0x10
 *           and readMapCellCode on row 7 and row 8 at column 0x11 + index,
 *           ORs each probed map code byte into work word +0x18 for row 7 and
 *           work word +0x1C for row 8 at bit offset index times eight, and
 *           queues a size-0x11 cue through func_801A4BC0 at each of the two
 *           cells. The signed conversion of the column at the map probe and
 *           the wide coordinates at the helper calls keep their own register
 *           forms. Takes no arguments, returns nothing, and its 0x38-byte
 *           frame saves $ra, $fp and $s0 through $s7. The span
 *           0x801F35A0-0x801F37A7 is one complete function of 0x208 bytes with
 *           its own prologue and one jr ra epilogue, so it is neither data nor
 *           a fragment; an exact scan of all 398 payloads under out/binaries
 *           found only its own bytes and a masked-jal scan found no
 *           relocation-different twin, so clone is ineligible. The exact
 *           neighbour lifts probeLeftColumnCodes and projectCueCellsProgress
 *           supplied the work-word accumulation, cue queue and map probe
 *           spelling of this map-cell family.
 * @status exact
 * @match 100.00
 * @residual none
 * The column word 0x110000 is materialised as a left shift before the first
 * row-cue loop and arithmetic-shifted back after it, which keeps the original
 * lui s6,0x11 and sra s4,s6,0x10 pair across the loop.
 */
void rebaseWorkCellGrid(void) {
  s16 col;
  s16 row1;
  s16 row2;
  s32 wideCol;
  s32 colWord;
  u8 i;

  if (FIELD_REF(s32, D_1F800044, 0x34) == 0x118000 &&
      FIELD_REF(s32, D_1F800044, 0x38) == 0x298000) {
    col = 0x11;
    row1 = 0x29;
    row2 = 0x2A;
    colWord = (s32)col << 16;
    i = 0u;
    do {
      func_80155038(col + i, row1, 0);
      func_801A4BC0(col + i, row1,
                    (FIELD_REF(s32, D_1F800044, 0x18) >> (i * 8)) & 0xFF);
      func_80155038(col + i, row2, 0);
      func_801A4BC0(col + i, row2,
                    (FIELD_REF(s32, D_1F800044, 0x1C) >> (i * 8)) & 0xFF);
      i += 1u;
    } while (i < 2u);
    FIELD_REF(u32, D_1F800044, 0x18) = 0;
    FIELD_REF(u32, D_1F800044, 0x1C) = 0;
    FIELD_REF(u32, D_1F800044, 0x38) = 0x78000;
    wideCol = colWord >> 16;
    col = (s16)wideCol;
    row1 = 7;
    row2 = 8;
    i = 0u;
    do {
      func_80155038(col + i, row1, 0x10);
      FIELD_REF(u32, D_1F800044, 0x18) |=
          (readMapCellCode(wideCol + i, row1) & 0xFF) << (i * 8);
      func_801A4BC0(col + i, row1, 0x11);
      func_80155038(col + i, row1 + 1, 0x10);
      FIELD_REF(u32, D_1F800044, 0x1C) |=
          (readMapCellCode(wideCol + i, row1 + 1) & 0xFF) << (i * 8);
      func_801A4BC0(col + i, row1 + 1, 0x11);
      i += 1u;
    } while (i < 2u);
  }
}
