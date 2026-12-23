#include "bof3/battle/battle03_internal.h"

/* @behavior Steps the oscillating factor byte 0x80146308 by two toward the
 * opposite bound: a value above 0x1E sets the direction latch 0x80146304 and a
 * zero value clears it, so the byte ramps up to 0x20 and back down to zero.
 * stateEnemySelectionEffect and updateSelectionEffectFactor copy the factor
 * to offsets +0x02 through +0x04 of the 12-byte D_80145BD4 records.
 * @source 0x801DD800
 * @status partial
 * @match 86.36
 * @residual Both addiu destinations and the final sb source use $a0 instead
 * of $v0. The other 19 instructions match at the same 88-byte size.
 */
void stepEffectOscillator(void) {
  u8* p;
  u8  value;
  u8  fallingBase;

  p = &selectionEffectFactor;
  value = *p;
  if (value > 0x1Eu) {
    selectionEffectFalling = 1u;
  }
  fallingBase = value;
  if (value == 0u) {
    selectionEffectFalling = 0u;
  }
  value += 2u;
  if (selectionEffectFalling == 1u) {
    value = (u8)(fallingBase - 2);
  }
  *p = value;
}
