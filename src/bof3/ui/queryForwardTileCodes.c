#include "bof3/ui/game00_internal.h"

extern u8 readMapCellCode(s16 col, s16 row); /* @source 0x80166CB0 */

/* @source 0x801C476C
 * @behavior Probes the four map cells from the packed column and row forward,
 *           normalizes class 0x20 codes and masks to the high nibble when
 *           option is set, and returns zero when a checked cell matches the low
 *           byte of value.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 queryForwardTileCodes(s32 arg0, s32 arg1, u8 value, u8 option) {
  s32 col;
  s32 row;
  u8 cells[4];
  s32 i;

  col = arg0 >> 16;
  row = arg1 >> 16;
  cells[0] = readMapCellCode(col, row);
  cells[1] = readMapCellCode(col + 1, row);
  cells[2] = readMapCellCode(col, row + 1);
  cells[3] = readMapCellCode(col + 1, row + 1);
  for (i = 0; i < 4; i++) {
    if ((cells[i] & 0xF0) == 0x20) {
      cells[i] &= 0x21;
    }
  }
  if (option != 0) {
    for (i = 0; i < 4; i++) {
      cells[i] &= 0xF0;
    }
  }
  if (cells[0] == value) {
    return 0;
  }
  if ((arg0 & 0xFFFF) != 0 && cells[1] == value) {
    return 0;
  }
  if ((arg1 & 0xFFFF) != 0 && cells[2] == value) {
    return 0;
  }
  if ((arg0 & 0xFFFF) != 0 && (arg1 & 0xFFFF) != 0) {
    if (cells[3] == value) {
      return 0;
    }
  } else {
    return 1;
  }
  return 1;
}
