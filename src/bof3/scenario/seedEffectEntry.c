#include "bof3/bof3.h"
#include <rand.h>

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */

s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F9E10
 * @behavior Seeds one 0x20-byte effect record handed in $a0: it stores 1 in the
 * lead byte at offset 0, 0 in byte 1, 0x10 in byte 2 and zeroes the words at
 * offsets 0x14 and 0x18. It forms a 24-bit radius/height word from one
 * rand() parity bit shifted left 16 and the low byte of a second rand() shifted
 * left 8, samples a third rand() masked with 0xFC0 as an angle, and scatters the
 * record's position words at offsets 4 and 8 around the scratchpad work object's
 * words at 0x34 and 0x38 by (word * sample) >> 12 using mathCosineFixed and
 * mathSineFixed. It then computes the shared distance at 0x8015477C of the two
 * seed words, shifts it left by 16 and stores that same word at offsets 0x1C
 * and 0x0C. It takes one argument, returns nothing, and its 0x30-byte frame
 * keeps $ra and $s0-$s2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedEffectEntry(u8* record) {
  s32 scale;
  s32 angle;
  s32 offset;
  s32 distance;
  /* Frame reservation only: the original owns 0x10 bytes of stack that no
   * instruction touches, so no use is made of this region. */
  u32 pad[4];

  record[0] = 1;
  record[1] = 0;
  record[2] = 0x10;
  *(s32*)(record + 0x18) = 0;
  *(s32*)(record + 0x14) = 0;
  scale = ((rand() % 2) << 16) | ((rand() & 0xFF) << 8);
  angle = rand() & 0xFC0;
  offset = (scale * mathCosineFixed(angle)) >> 12;
  *(s32*)(record + 4) = *(s32*)(workPointerCell + 0x34) + offset;
  *(s32*)(record + 8) =
      *(s32*)(workPointerCell + 0x38) +
      ((scale * mathSineFixed(angle)) >> 12);
  distance = sampleMapHeight(*(s32*)(record + 4), *(s32*)(record + 8)) << 16;
  *(s32*)(record + 0x1C) = distance;
  *(s32*)(record + 0x0C) = distance;
}
