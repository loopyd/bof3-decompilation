#include "bof3/bof3.h"

extern u8 D_8014832E; /* @source 0x8014832E @kind unknown */
extern u16 D_80010008; /* @source 0x80010008 @kind unknown */

void renderSemiTransSprite(s16 arg0, s16 arg1, u8 arg2);
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4); /* @source 0x8014F800 @kind function */

/* @source 0x801F3FF8
 * @behavior When the shared display-enable byte 0x8014832E holds any of bits
 *           0x1B, emits the semi-transparent sprite table entries 4 at (x, y)
 *           and 5 at (x + 0x80, y) through this overlay's renderSemiTransSprite,
 *           then submits the main-RAM texture whose handle is the 0x80010000
 *           base plus the shared halfword D_80010008 at (x + 4, y + 4) with
 *           shade 0 and flag 0xFF through drawEncodedTextAt. Both coordinates are
 *           narrowed to signed halfwords at the calls; takes two signed
 *           halfword coordinates and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderMarkerSpritePair(s16 arg0, s16 arg1) {
  s16 y;

  if ((D_8014832E & 0x1bu) != 0u) {
    y = arg1;
    renderSemiTransSprite(arg0, y, 4u);
    renderSemiTransSprite((s16)(arg0 + 0x80), y, 5u);
    drawEncodedTextAt((s16)(arg0 + 4), (s16)(arg1 + 4), 0, 0xffu,
                  0x80010000u + (u32)D_80010008);
  }
}
