#include "bof3/bof3.h"
#include <rand.h>

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */

s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F8478
 * @behavior Seeds one 0x1C-byte work record handed in $a0: it stores 1 in the
 * claim byte at offset 0, 0 in byte 1, 8 in countdown byte 2, 0 in byte 3, 1 in
 * re-arm byte 4 and zeroes the word at offset 8. It draws a 0x7FF angle from one
 * rand(), a 0xFFF angle from a second, and a signed radial span from the
 * parity of a third rand() shifted left 12 combined with the low 12 bits of a
 * fourth; it then scatters the record position triple from the scratchpad work
 * object's words at 0x34, 0x38 and 0x3C: the first two add ((span * ((sin *
 * cos) >> 12)) >> 8) and ((span * ((sin * sin) >> 12)) >> 8) and the z word
 * adds the unshifted span * cos plus 0x2000000. Each scatter reads the pointer
 * cell afresh; it takes the record in $a0, returns nothing, and its 0x28-byte
 * frame keeps $ra and $s0-$s4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedClaimedRecord(u8* record) {
  u16 angleA;
  u16 angleB;
  s16 span;

  record[0] = 1;
  record[1] = 0;
  record[2] = 8;
  record[3] = 0;
  *(u32*)(record + 8) = 0;
  record[4] = 1;
  angleA = rand() & 0x7FF;
  angleB = rand() & 0xFFF;
  span = (s16)(((rand() % 2) << 12) | (rand() & 0xFFF));
  *(s32*)(record + 0xC) =
      *(s32*)(workPointerCell + 0x34) +
      ((span * ((mathSineFixed(angleA) * mathCosineFixed(angleB)) >> 12)) >> 8);
  *(s32*)(record + 0x10) =
      *(s32*)(workPointerCell + 0x38) +
      ((span * ((mathSineFixed(angleA) * mathSineFixed(angleB)) >> 12)) >> 8);
  *(s32*)(record + 0x14) = *(s32*)(workPointerCell + 0x3C) +
                           (span * mathCosineFixed(angleA)) + 0x2000000;
}
