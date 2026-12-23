#include "bof3/ui/game00_internal.h"

/* @behavior Marks the current palette range's source colors as high-bit colors.
 * @source 0x80196B9C
 * @status partial
 * @match 78.33
 * @residual At +0x28 the original guards divu with bnez v0, nop, break 7; the current assembler omits the guard. The loop also uses different registers for the palette base, row and work pointer.
 */
void markPaletteHighBits(void) {
  u8*           work;
  u8            table_index;
  u32           value;
  u32           divisor;
  u32           remainder;
  u8            start;
  u32           stride;
  volatile u16* colors;
  u32           color_index;
  u32           count;
  u8            row;
  u8*           loop_work;

  work = SPAD_PTR_SLOT(u8, 0x44u);
  table_index = work[0x28];
  value = work[0x27];
  divisor = paletteRangeDivisorTable[table_index];
  start = value / divisor;
  remainder = value % divisor;
  stride = paletteRangeStrideTable[table_index];
  row = stride * remainder;
  if ((work[0x24] & 4u) != 0u) {
    start += 0x10u;
  }
  count = paletteRangeCountTable[table_index] << 4;
  loop_work = work;
  color_index = 1u;
  if (color_index < count) {
    colors = &PSX_PTR(volatile u16, 0x80037800u)[start * 256u];
    do {
      colors[row + color_index] |= 0x8000u;
      color_index++;
    } while (color_index < (paletteRangeCountTable[loop_work[0x28]] << 4));
  }
  paletteStageSerial = 1u;
}
