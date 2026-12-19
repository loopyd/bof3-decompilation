#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell this overlay publishes. The original
 * re-reads the cell for every loop bound and depth sample, so the body spells
 * the named cell inside each expression instead of keeping one pointer. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* Resident map base pointer word of the main executable: the first grid is
 * addressed as this word plus row times the resident stride byte plus column. */
extern u32 stampMapBase; /* @source 0x8014931C @kind unknown */

/* Halfword of the main executable that offsets the second grid in whole words:
 * that grid starts four times this halfword bytes into the resident map block
 * at 0x80104000. */
extern u16 D_8010402A; /* @source 0x8010402A @kind data */

/* Band table of this payload at 0x801F364C: four 4-byte entries, the record
 * halfword 0x36 selecting one. Each entry holds the first column, the first
 * row, the one-past-last column and the one-past-last row of the band's
 * rectangle. The fourth entry shares the handler run words at 0x801F3658,
 * whose first byte is above its last-column byte and so selects no cell. */
typedef struct BandCells {
  u8 firstCol;
  u8 firstRow;
  u8 lastCol;
  u8 lastRow;
} BandCells;

extern BandCells bandCellTable[]; /* @source 0x801F364C @kind data */

/* Resident distance helper of the main executable. It takes a signed 16.16
 * word pair as its two coordinates and answers their signed distance as a
 * halfword, which this overlay reads back as a signed halfword. */
extern s32 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C @kind function */

/* @source 0x801F2DE8
 * @behavior Repaints both map grids for one band of the work record published
 *           at the scratchpad pointer cell 0x1F800044. The record halfword
 *           0x36 selects one entry of this payload's band table at 0x801F364C,
 *           whose two columns and two rows delimit the band's rectangle in the
 *           resident map grid.
 *           The first double loop walks that rectangle column-major and stamps
 *           every cell of the map block that the shared pointer word
 *           0x8014931C names, at row times the resident row stride byte at
 *           0x80104000 plus column, with 0x21 when the record depth halfword
 *           0x3E differs from -0x200 and with 0 otherwise.
 *           The second double loop walks the same rectangle again and asks the
 *           shared distance helper 0x8015477C for the signed halfword distance
 *           of the cell's 16.16 column and row, forms -(2 * depth) minus that
 *           distance, divides the difference by 32 and stores the quotient in
 *           the second grid, which starts four times the halfword 0x8010402A
 *           bytes into the same 0x80104000 map block, again at row times the
 *           stride byte plus column.
 *           Every bound and the depth sample are re-read through the scratchpad
 *           cell on each pass, so the loops follow a record that a handler moves
 *           between passes; the stride byte and the 0x8010402A halfword are read
 *           inside the loops for the same reason. The body takes no arguments,
 *           returns nothing, calls only the distance helper once per cell of the
 *           second pass, and keeps $ra and $s0 to $s2 in its 0x20-byte frame.
 *
 *           Boundary and levers: the payload span 0x801F2DE8-0x801F306F is one
 *           complete function of 0x288 bytes that opens on a pointer-cell load
 *           ahead of its frame, closes on its own jr $ra, and is called by the
 *           two exact handlers 0x801F2C48 and 0x801F2D28 of this target, so it
 *           is neither data nor a fragment and the data and carve levers do not
 *           apply. No other payload holds this body's band table, map pointer
 *           word and distance call, so no clone dry-run was owed. The band
 *           table is one record type so all four fields share a table base,
 *           which is the address form the original emits.
 *           Measured spellings of the second pass: the stored `d / 32` in one
 *           expression with the index as `(base << 2) + row * stride + col`
 *           measured 141 of 162 instructions; splitting the signed division out
 *           of the store statement measured 157; re-associating the store index
 *           to add the column before the row stride measured 158; the retained
 *           form, a separate quotient local and the explicit sign fix, measured
 *           160, and every recorded spelling of the quotient left the same
 *           two-instruction register choice at +0x01e8.
 * @status partial
 * @match 98.77
 * @residual 160 of 162 instructions match at 648 -> 648 bytes. The frame, both
 *           loops, the whole first pass and the signed division-by-32 sequence
 *           agree; the first mismatch is +0x01e8 (instruction 122), where the
 *           original writes the quotient into $a0 with `sra a0,v1,5` and stores
 *           it from $a0, while this build writes the shift in place into the
 *           dividend register $v1 with `sra v1,v1,5` and stores $v1. Both
 *           differences are that one quotient register choice.
 */
void stampBandCellGrids(void) {
  s32 col;
  s32 row;
  s32 d;
  s32 dist;
  s32 q;
  u8 mask;

  mask = (*(s16*)(D_1F800044 + 0x3E) != -0x200) ? 0x21 : 0;
  for (col = bandCellTable[*(s16*)(D_1F800044 + 0x36)].firstCol;
       col < bandCellTable[*(s16*)(D_1F800044 + 0x36)].lastCol; col++) {
    for (row = bandCellTable[*(s16*)(D_1F800044 + 0x36)].firstRow;
         row < bandCellTable[*(s16*)(D_1F800044 + 0x36)].lastRow; row++) {
      *(u8*)(stampMapBase + row * PSX_PTR(u8, 0x80104000u)[0] + col) = mask;
    }
  }
  for (col = bandCellTable[*(s16*)(D_1F800044 + 0x36)].firstCol;
       col < bandCellTable[*(s16*)(D_1F800044 + 0x36)].lastCol; col++) {
    for (row = bandCellTable[*(s16*)(D_1F800044 + 0x36)].firstRow;
         row < bandCellTable[*(s16*)(D_1F800044 + 0x36)].lastRow; row++) {
      dist = sampleMapHeight(col << 16, row << 16);
      d = -(*(s16*)(D_1F800044 + 0x3E) << 1) - (s16)dist;
      q = d / 32;
      PSX_PTR(u8, 0x80104000u)[(D_8010402A << 2) + col +
                               row * PSX_PTR(u8, 0x80104000u)[0]] = q;
    }
  }
}
