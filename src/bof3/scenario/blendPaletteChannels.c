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
 * unchanged when it already equals the average. It returns 1 and uses an
 * computes the step toward that average as a ternary on the truncated target.
 * @status partial
 * @match 38.04
 * @residual The retained body keeps 35 of the original 92 instruction
 * words identical: the multiply high word is allocated to $t9 instead of the
 * original $s0 so the 8-byte frame is absent, and the channel values stay
 * zero-extended inside the step pack. The statement order, both loops, the
 * 0x801F6C84 table-free body and the channel-step branches follow the original.
 */
s32 blendPaletteChannels(u32 arg0) {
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
  u16 target;
  u32 flag;
  u32 packed;
  u32 shifted;

  base = 0x80037800u;
  row = 0u;
  do {
    if ((row & 0xffu) != 0xbu) {
      col = 0u;
      rowBase = base + (row & 0xffu) * 0x200u;
      do {
        cell = PSX_PTR(u16, (col & 0xffffu) * 2u + rowBase);
        color = *cell;
        red = color & 0x1fu;
        rgb = color & 0xffffu;
        green = (rgb >> 5) & 0x1fu;
        blue = (rgb >> 10) & 0x1fu;
        average = (red + green + blue) / 3;
        target = average;
        flag = color & 0x8000u;
        if ((arg0 & 0xFFu) != 0u) {
          packed = (color & 0x8000u) | (average << 10);
          shifted = average << 5;
          packed = packed | shifted;
          *cell = (u16)(average | packed);
        } else {
          if (red != target) {
            red = (target - red >= 0) ? red + 1 : red - 1;
          }
          if (green != target) {
            green = (target - green >= 0) ? green + 1 : green - 1;
          }
          if (blue != target) {
            blue = (target - blue >= 0) ? blue + 1 : blue - 1;
          }
          packed = flag | (blue << 10);
          packed = packed | (green << 5);
          packed = packed | red;
          *PSX_PTR(u16, (col & 0xffffu) * 2u + rowBase) = (u16)packed;
        }
        col++;
      } while ((col & 0xffffu) < 0x100u);
    }
    row++;
  } while ((row & 0xffu) < 0x20u);

  paletteStageSerialState = 1u;
  return 1;
}
