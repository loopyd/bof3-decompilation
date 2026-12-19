#include "bof3/ui/game00_internal.h"

/* @behavior Reads the four forward map cells from the packed (x, y) cell
 * coordinates through readMapCellCode, masks every sampled code to its high
 * nibble when option is set, and returns 1 only when the first cell equals
 * value, the second equals the first while the x fraction is nonzero, the
 * third equals value while the y fraction is nonzero, and the fourth equals
 * value while both fractions are nonzero.
 * @source 0x801C3A18
 * @status partial
 * @match 80.90
 * @residual Combined trailing checks compile as one boolean join; explicit
 * guard nesting is the next probe.
 */
u8 queryTileForwardUniform(s32 arg0, s32 arg1, u8 value, u8 option) {
  u8  cells[4];
  s32 col;
  s32 row;
  s32 i;

  col = arg0 >> 16;
  row = arg1 >> 16;
  cells[0] = readMapCellCode(col, row);
  cells[1] = readMapCellCode(col + 1, row);
  cells[2] = readMapCellCode(col, row + 1);
  cells[3] = readMapCellCode(col + 1, row + 1);
  if (option != 0) {
    for (i = 0; i < 4; i++) {
      cells[i] &= 0xF0;
    }
  }
  if (cells[0] != value) {
    return 0;
  }
  if ((arg0 & 0xFFFF) != 0) {
    if (cells[1] != cells[0]) {
      return 0;
    }
  }
  if ((arg1 & 0xFFFF) != 0) {
    if (cells[2] != value) {
      return 0;
    }
  }
  if ((arg0 & 0xFFFF) != 0) {
    if ((arg1 & 0xFFFF) != 0) {
      if (cells[3] != value) {
        return 0;
      }
    }
  }
  return 1;
}
