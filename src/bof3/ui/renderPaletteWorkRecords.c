#include "bof3/ui/game00_internal.h"

/* @behavior Advances active palette work records and writes their adjusted
 * colors into the shared palette buffer.
 * @source 0x8019625C
 * @status partial
 * @match 72.41
 * @residual 126/174 instructions, 704 original bytes versus 696 current.
 * Both divu guards are absent. The step division and table index load repeat;
 * row registers and zero-color store scheduling differ.
 */
void renderPaletteWorkRecords(void) {
  GamePaletteEntry* entry;
  s32               entry_index;
  s32               color_index;
  s32               count;
  u8                scale;
  u8                divisor;
  u8                source_row;
  u8                destination_row;
  u8                source_index;
  u8                destination_index;
  volatile u16*     source;
  volatile u16*     destination;
  u16               color;
  s8                red;
  s8                green;
  s8                blue;
  u8                high_bit;

  for (entry_index = 0; entry_index < 0x20; entry_index++) {
    entry = &D_80145BD4[entry_index];
    if ((entry->flags & 1) != 0) {
      scale = entry->table_index;
      divisor = paletteRecordDivisorTable[scale];
      source_row = entry->field_01 / divisor;
      source_index = entry->field_01 % divisor;
      destination_row = destination_index = entry->step;
      destination_index %= divisor;
      destination_row /= divisor;
      scale = paletteRecordScaleTable[scale];
      count = paletteRecordCountTable[entry->table_index] << 4;
      source_index = (u8)(scale * source_index);
      destination_index = (u8)(scale * destination_index);
      source = &g_PaletteDst[source_row * 256u];
      destination = &g_PaletteDst[destination_row * 256u];

      for (color_index = 0; color_index < count; color_index++) {
        high_bit = 1u;
        if ((entry->flags & 2u) == 0u) {
          high_bit = (u8)(source[source_index + color_index] >> 15);
        }
        color = source[source_index + color_index];

        red = (s8)(color & 0x1fu);
        blue = (s8)((color >> 10) & 0x1fu);
        green = (s8)((color >> 5) & 0x1fu);

        red = (s8)(red + entry->red_offset);
        red = red >= 0 ? (red < 32 ? red : 31) : 0;

        green = (s8)(green + entry->green_offset);
        green = green >= 0 ? (green < 32 ? green : 31) : 0;

        blue = (s8)(blue + entry->blue_offset);
        blue = blue >= 0 ? (blue < 32 ? blue : 31) : 0;

        if (color_index == 0u) {
          destination[destination_index] = 0u;
        } else {
          destination[destination_index + color_index] =
              (high_bit << 15) | (blue << 10) | (green << 5) | red;
        }
      }

      paletteStageSerial = 1u;
      if ((entry->flags & 0x40u) != 0u) {
        entry->flags &= 0xbfu;
        entry->target[0x27] = entry->step;
        if ((entry->flags & 0x80u) != 0u) {
          entry->target[0x24] |= 4u;
        }
      }
    }
  }
}
