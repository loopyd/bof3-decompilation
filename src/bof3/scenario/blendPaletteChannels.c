#include "bof3/bof3.h"

extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* @source 0x801FCA3C
 * @behavior Overlay palette helper: it rewrites the shadow palette block at
 * 0x80037800, 0x20 rows of 0x100 halfwords, skipping row 0xB, and publishes 1
 * in the shared palette-stage serial paletteStageSerialState. For each halfword it splits
 * the low 15 bits into three 5-bit channels and keeps bit 15 as the flag. When
 * the low byte of its first argument is non-zero it flattens every colour by
 * replicating the signed average of the three channels into all three fields;
 * otherwise it steps each channel one unit toward the average, leaving it
 * unchanged when it already equals the average. It returns 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 blendPaletteChannels(u32 immediateGrayscale) {
  s32 result;
  u32 row;
  u32 col;
  u32 base;
  u32 rowBase;
  u16* cell;
  s32 color;
  u32 rgb;
  u16 red;
  u16 green;
  u16 blue;
  s32 average;
  s32 redValue;
  s32 step;
  u16 target;
  u16 flag;
  u32 packed;
  u32 shifted;

  row = 0u;
  base = 0x80037800u;
  do {
    if ((row & 0xffu) != 0xbu) {
      col = 0u;
      rowBase = (row & 0xffu) * 0x200u + base;
      do {
        cell = PSX_PTR(u16, (col & 0xffffu) * 2u + rowBase);
        color = *cell;
        red = color & 0x1fu;
        rgb = color & 0xffffu;
        green = (rgb >> 5) & 0x1fu;
        blue = (rgb >> 10) & 0x1fu;
        flag = color & 0x8000u;
        redValue = red;
        average = (redValue + green + blue) / 3;
        target = average;
        if ((immediateGrayscale & 0xFFu) != 0u) {
          packed = (color & 0x8000u) | (average << 10);
          shifted = average << 5;
          packed = packed | shifted;
          *cell = (u16)(average | packed);
        } else {
          if (redValue != target) {
            redValue = (target - redValue >= 0) ? redValue + 1 : redValue - 1;
            red = redValue;
          }
          if (green != target) {
            step = green;
            step = (target - step >= 0) ? step + 1 : step - 1;
            green = step;
          }
          if (blue != target) {
            step = blue;
            step = (target - step >= 0) ? step + 1 : step - 1;
            blue = step;
          }
          *PSX_PTR(u16, (col & 0xffffu) * 2u + rowBase) =
              (u16)(red | (flag | (blue << 10) | (green << 5)));
        }
        col++;
      } while ((col & 0xffffu) < 0x100u);
    }
    row++;
  } while ((row & 0xffu) < 0x20u);

  result = 1;
  paletteStageSerialState = result;
  return result;
}
