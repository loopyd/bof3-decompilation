#include "bof3/ui/game00_internal.h"

extern u8 readMapCellCode(s16 col, s16 row); /* @source 0x80166CB0 */

/* @source 0x801C48FC
 * @behavior Probes the four forward map cells and, on exact coordinate
 *           boundaries, the backward column, row, and corner cells, normalizes
 *           their codes the same way, and returns zero when a checked cell
 *           matches the low byte of value.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 queryBoundaryTileCodes(s32 arg0, s32 arg1, u8 value, u8 option) {
  u8 cells[4];
  s32 i;

  cells[0] = readMapCellCode(arg0 >> 16, arg1 >> 16);
  cells[1] = readMapCellCode((arg0 >> 16) + 1, arg1 >> 16);
  cells[2] = readMapCellCode(arg0 >> 16, (arg1 >> 16) + 1);
  cells[3] = readMapCellCode((arg0 >> 16) + 1, (arg1 >> 16) + 1);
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
  if (cells[1] == value) {
    return 0;
  }
  if (cells[2] == value) {
    return 0;
  }
  if (cells[3] == value) {
    return 0;
  }
  if ((arg0 & 0xFFFF) == 0) {
    cells[0] = readMapCellCode((arg0 >> 16) - 1, arg1 >> 16);
    cells[1] = readMapCellCode((arg0 >> 16) - 1, (arg1 >> 16) + 1);
    if ((cells[0] & 0xF0) == 0x20) {
      cells[0] &= 0x21;
    }
    if ((cells[1] & 0xF0) == 0x20) {
      cells[1] &= 0x21;
    }
    if (option != 0) {
      for (i = 0; i < 4; i++) {
        cells[i] &= 0xF0;
      }
    }
    if (cells[0] == value) {
      return 0;
    }
    if (cells[1] == value) {
      return 0;
    }
  }
  if ((arg1 & 0xFFFF) == 0) {
    cells[0] = readMapCellCode(arg0 >> 16, (arg1 >> 16) - 1);
    cells[1] = readMapCellCode((arg0 >> 16) + 1, (arg1 >> 16) - 1);
    if ((cells[0] & 0xF0) == 0x20) {
      cells[0] &= 0x21;
    }
    if ((cells[1] & 0xF0) == 0x20) {
      cells[1] &= 0x21;
    }
    if (option != 0) {
      for (i = 0; i < 4; i++) {
        cells[i] &= 0xF0;
      }
    }
    if (cells[0] == value) {
      return 0;
    }
    if (cells[1] == value) {
      return 0;
    }
  }
  if ((arg0 & 0xFFFF) == 0 && (arg1 & 0xFFFF) == 0) {
    cells[0] = readMapCellCode((arg0 >> 16) - 1, (arg1 >> 16) - 1);
    if (option != 0) {
      cells[0] &= 0xF0;
    }
    if (cells[0] != value) {
      return 1;
    }
  } else {
    return 1;
  }
  return 0;
}
