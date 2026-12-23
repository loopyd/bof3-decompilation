#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell this overlay publishes. The original
 * re-reads the cell for the loop bounds and the depth sample, so the body
 * spells the named cell where a fresh sample is needed instead of keeping one
 * pointer across the writes.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Resident map base pointer word of the main executable: the byte grid is
 * addressed as this word plus row times the resident row stride plus column. */
extern u32 stampMapBase; /* @source 0x8014931C @kind unknown */

/* Halfword of the main executable that offsets the distance grid in whole
 * words: that grid starts four times this halfword bytes into the resident
 * map block at 0x80104000. */
extern u16 D_8010402A; /* @source 0x8010402A @kind data */
extern u32 D_80104030[]; /* @source 0x80104030 @kind data */

/* Band table of this payload at 0x801F4218: four 4-byte records holding the
 * first column, the first row, the one-past-last column and the one-past-last
 * row of the band rectangle the scratchpad work record halfword 0x36 selects.
 * Addressed as four byte symbols one apart so every field keeps its own base,
 * with a byte offset of four times the record index. */
extern u8 D_801F4218[]; /* @source 0x801F4218 @kind data */
extern u8 D_801F4219[]; /* @source 0x801F4219 @kind data */
extern u8 D_801F421A[]; /* @source 0x801F421A @kind data */
extern u8 D_801F421B[]; /* @source 0x801F421B @kind data */

/* Fill table of this payload at 0x801F4228: two eleven-byte rows, the flag
 * answer selecting the row and the cell counter the byte within it. */
extern u8 D_801F4228[]; /* @source 0x801F4228 @kind data */

/* Shared main-RAM flag bank whose bit the work record halfword 0x34 names. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Shared flag tester and resident distance helper of the main executable. */
extern s32 testSharedFlagBit(u32 flag_base, s32 bit_index); /* @source 0x8015B5D4 */
extern s32 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C @kind function */

/* @source 0x801F2EA8
 * @behavior Stamps the map cell grids for the work run that the scratchpad
 *           work record halfword 0x36 selects. It first tests the flag bit the
 *           work record halfword 0x34 names in the shared main-RAM flag bank
 *           0x80144F28 through the shared flag tester testSharedFlagBit.
 *           For run zero it walks the first band of the four 4-byte band
 *           records at 0x801F4218 column-major and writes the byte mask 0x11
 *           (zero when work byte 2 reads 2) into the byte map grid the shared
 *           pointer word 0x8014931C names, at row times the resident row stride
 *           byte at 0x80104000 plus column.
 *           For every other run it walks the band the same record selects and
 *           writes the broadcast byte of the eleven-cell fill row at 0x801F4228
 *           the flag answer selects into the dword cell array at 0x80104030 at
 *           the same cell index, counting cells across columns.
 *           A final double loop over the same band's columns and rows asks the
 *           shared distance helper 0x8015477C for the signed halfword distance
 *           of the cell's 16.16 column and row, forms -(2 * depth) minus that
 *           distance, divides the difference by 32 and stores the quotient in
 *           the distance grid four times the halfword 0x8010402A bytes into the
 *           map block at 0x80104000, at row times the stride byte plus column.
 *           The bounds and depth sample are re-read through the scratchpad cell
 *           on each pass, so the loops follow a work record a handler moves
 *           between passes. The body takes no arguments, returns nothing, calls
 *           the flag tester once and the distance helper once per cell of the
 *           last pass, and keeps $ra and $s0 to $s2 in its 0x20-byte frame.
 *
 *           Boundary and levers: the payload span 0x801F2EA8-0x801F3273 is one
 *           complete function of 0x3CC bytes that opens on a pointer-cell load
 *           ahead of its frame, closes on its own jr $ra, and is called by the
 *           four step handlers 0x801F2C5C, 0x801F2D18, 0x801F2DA0 and 0x801F2E14
 *           of this target, so it is neither data nor a fragment and the data
 *           and carve levers do not apply. No other payload holds this body's
 *           fill table, band table and three-pass grid walk, so no clone dry-run
 *           was owed. The nearest exact-shape sibling is the area086 band grid
 *           stamp at 0x801F2DE8, which carries two passes and a record-typed
 *           band table; this span writes two separate grids selected by the run
 *           and uses one byte symbol per band field.
 * @status partial
 * @match 87.65
 * @residual 213 of 243 instructions match at the original 972 bytes. The frame,
 *           all three passes, loop bounds, grid stores and the distance pass
 *           agree; the first difference is at +0x0038 (instruction 14), where
 *           the original keeps the flag answer in $t1 and this build holds it
 *           in $a0, and the path-B temporaries differ with it (original $t2
 *           for 12 * flag, $t3 for the fill table base, $t4 for the multiply
 *           result; this build $t2/$v1/$t3). The path-B fill pointer and store
 *           address also differ: the original rebuilds 11 * flag per column
 *           and adds the cell count before incrementing a cell pointer with
 *           the 0x80104030 base reached through %hi/%lo displacement, while
 *           this build precomputes 11 * flag, adds the cell count first and
 *           materialises the 0x80104030 base. Declaration order, u8/u32 flag
 *           and cell types, loop-increment placement, inline fill,
 *           two-dimensional table declaration, pointer-order and shifted
 *           index variants were all measured and none exceeded this score;
 *           the remainder is the compiler's local-alloc and loop-motion
 *           tie-break.
 */
void stampRunCellGrids(void) {
  s32 col;
  s32 row;
  s32 flag;
  s32 cell;
  u8 fill;
  s32 dist;
  s32 d;
  s32 q;
  u8* fillSrc;

  cell = 0;
  flag = testSharedFlagBit((u32)&exeFlagBank, *(u16*)(D_1F800044 + 0x34));
  if (*(s16*)(D_1F800044 + 0x36) == 0) {
    for (col = D_801F4218[(*(s16*)(D_1F800044 + 0x36)) << 2];
         col < D_801F421A[(*(s16*)(D_1F800044 + 0x36)) << 2]; col++) {
      for (row = D_801F4219[(*(s16*)(D_1F800044 + 0x36)) << 2];
           row < D_801F421B[(*(s16*)(D_1F800044 + 0x36)) << 2]; row++) {
        *(u8*)(stampMapBase + row * PSX_PTR(u8, 0x80104000u)[0] + col) =
            (D_1F800044[2] != 2) ? 0x11 : 0;
      }
    }
  } else {
    for (col = D_801F4218[(*(s16*)(D_1F800044 + 0x36)) << 2];
         col < D_801F421A[(*(s16*)(D_1F800044 + 0x36)) << 2]; col++) {
      fillSrc = D_801F4228 + cell;
      for (row = D_801F4219[(*(s16*)(D_1F800044 + 0x36)) << 2];
           row < D_801F421B[(*(s16*)(D_1F800044 + 0x36)) << 2]; row++) {
        fill = fillSrc[flag * 11];
        fillSrc++;
        cell++;
        D_80104030[row * PSX_PTR(u8, 0x80104000u)[0] + col] =
            ((u32)fill << 24) | ((u32)fill << 16) | ((u32)fill << 8) | fill;
      }
    }
  }
  for (col = D_801F4218[(*(s16*)(D_1F800044 + 0x36)) << 2];
       col < D_801F421A[(*(s16*)(D_1F800044 + 0x36)) << 2]; col++) {
    for (row = D_801F4219[(*(s16*)(D_1F800044 + 0x36)) << 2];
         row < D_801F421B[(*(s16*)(D_1F800044 + 0x36)) << 2]; row++) {
      dist = sampleMapHeight(col << 16, row << 16);
      d = -(*(s16*)(D_1F800044 + 0x3E) << 1) - (s16)dist;
      q = d / 32;
      PSX_PTR(u8, 0x80104000u)[(D_8010402A << 2) + col +
                               row * PSX_PTR(u8, 0x80104000u)[0]] = q;
    }
  }
}
