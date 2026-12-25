#include "bof3/ui/game00_internal.h"

/* Overlay edge submitter: queues one two-point primitive through the shared
 * primitive cursor. */
/* @source 0x801AF0F4 @kind function */
extern void func_801AF0F4(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 red,
                          u8 green, u8 blue, u8 mode);

/* Shared clut bank byte of the resident executable. */
extern s8 clutBank; /* @source 0x80144952 @kind data */

/* @source 0x801AEBA0
 * @behavior Draws the four edge segments of one rectangle border in the shared
 *           clut colour selected by clutBank, queueing each edge through the
 *           overlay submitter at 0x801AF0F4. The low bit of the flag argument
 *           selects which of the two texture-page draw modes each edge pair
 *           uses: edges one and four take mode two when it is set and mode one
 *           when it is clear, while edges two and three take the opposite.
 * @status exact
 * @match 100.00
 * @residual none
 */
void func_801AEBA0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
  s32 modeA;
  s32 modeB;
  u32 paletteOffset;
  u16 color;
  s32 red;
  s32 green;
  s32 blue;
  s32 bottom;
  s32 right;

  modeA = 2;
  if ((arg4 & 1) == 0)
    modeA = 1;
  modeB = 1;
  if ((arg4 & 1) == 0)
    modeB = 2;

  bottom = arg1 + arg3;
  paletteOffset = ((u32)clutBank << 6) | 0x20;
  color = *(u16 *)(PSX_PTR(u8, 0x80033A08u) + paletteOffset);
  red = (color & 0x1F) << 3;
  green = (color >> 2) & 0xF8;
  blue = (color >> 7) & 0xF8;

  func_801AF0F4((s16)arg0, (s16)arg1, (s16)arg0, (s16)(bottom - 1), (u8)red,
                (u8)green, (u8)blue, (u8)modeA);
  right = arg0 + arg2;
  func_801AF0F4((s16)arg0, bottom, (s16)(right - 1), bottom, (u8)red,
                (u8)green, (u8)blue, (u8)modeB);
  func_801AF0F4((s16)right, (s16)bottom, (s16)right, (s16)(arg1 + 1), (u8)red,
                (u8)green, (u8)blue, (u8)modeB);
  func_801AF0F4((s16)right, (s16)arg1, (s16)(arg0 + 1), (s16)arg1, (u8)red,
                (u8)green, (u8)blue, (u8)modeA);
}