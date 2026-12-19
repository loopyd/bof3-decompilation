#include "bof3/ui/game00_internal.h"

/* @behavior Reads the four forward map cells from the packed (x, y) cell
 * coordinates through readMapCellCode, masks every sampled code to its high
 * nibble when option is set, and returns 1 only when all four cells equal
 * value. When the x fraction is zero it also requires the two cells of the
 * backward column at x - 1 to equal value, when the y fraction is zero the two
 * cells of the backward row at y - 1 to equal value, and when both fractions
 * are zero the backward corner at (x - 1, y - 1) to equal value.
 * @source 0x801C3B78
 * @status exact
 * @match 100.00
 * @residual none
 * them from the packed arguments.
 */
u8 queryTileBoundaryUniform(s32 arg0, s32 arg1, u8 value, u8 option) {
  u8  cells[4];
  s32 i;

  cells[0] = readMapCellCode(arg0 >> 16, arg1 >> 16);
  cells[1] = readMapCellCode((arg0 >> 16) + 1, arg1 >> 16);
  cells[2] = readMapCellCode(arg0 >> 16, (arg1 >> 16) + 1);
  cells[3] = readMapCellCode((arg0 >> 16) + 1, (arg1 >> 16) + 1);
  if (option != 0) {
    for (i = 0; i < 4; i++) {
      cells[i] &= 0xF0;
    }
  }
  if (cells[0] != value) {
    return 0;
  }
  if (cells[1] != cells[0]) {
    return 0;
  }
  if (cells[2] != cells[1]) {
    return 0;
  }
  if (cells[3] != cells[2]) {
    return 0;
  }
  if ((arg0 & 0xFFFF) == 0) {
    cells[0] = readMapCellCode((arg0 >> 16) - 1, arg1 >> 16);
    cells[1] = readMapCellCode((arg0 >> 16) - 1, (arg1 >> 16) + 1);
    if (option != 0) {
      for (i = 0; i < 2; i++) {
        cells[i] &= 0xF0;
      }
    }
    if (cells[0] != value) {
      return 0;
    }
    if (cells[1] != cells[0]) {
      return 0;
    }
  }
  if ((arg1 & 0xFFFF) == 0) {
    cells[0] = readMapCellCode(arg0 >> 16, (arg1 >> 16) - 1);
    cells[1] = readMapCellCode((arg0 >> 16) + 1, (arg1 >> 16) - 1);
    if (option != 0) {
      for (i = 0; i < 2; i++) {
        cells[i] &= 0xF0;
      }
    }
    if (cells[0] != value) {
      return 0;
    }
    if (cells[1] != cells[0]) {
      return 0;
    }
  }
  if ((arg0 & 0xFFFF) == 0) {
    if ((arg1 & 0xFFFF) == 0) {
      cells[0] = readMapCellCode((arg0 >> 16) - 1, (arg1 >> 16) - 1);
      if (option != 0) {
        cells[0] &= 0xF0;
      }
      if (cells[0] != value) {
        return 0;
      }
    }
  }
  return 1;
}
