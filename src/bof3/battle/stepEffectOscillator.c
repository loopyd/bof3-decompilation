#include "bof3/battle/battle03_internal.h"

/* @behavior Steps the oscillating factor byte 0x80146308 by two toward the
 * opposite bound: a value above 0x1E sets the direction latch 0x80146304 and a
 * zero value clears it, so the byte ramps up to 0x20 and back down to zero.
 * stateEnemySelectionEffect and updateSelectionEffectFactor copy the factor
 * to offsets +0x02 through +0x04 of the 12-byte D_80145BD4 records.
 * @source 0x801DD800
 * @status partial
 * @match 81.82
 * @residual allocation/scheduling: 18/22 instructions match at the same
 * 88-byte size. The original keeps the stepped result in $v0 and keeps an extra
 * copy of the loaded byte in $a1 for the falling arm (`move a1,a0` filling the
 * delay slot of the second test); this candidate allocates the result to $a1
 * with no copy, so that delay slot is empty and the two `addiu` plus the final
 * `sb` name $a1 instead of $v0/$a1.
 */
void stepEffectOscillator(void) {
  u8* p;
  u8  value;
  u8  next;

  p = &selectionEffectFactor;
  value = *p;
  if (value > 0x1Eu) {
    selectionEffectFalling = 1u;
  }
  if (value == 0u) {
    selectionEffectFalling = 0u;
  }
  next = value + 2u;
  if (selectionEffectFalling == 1u) {
    next = value - 2u;
  }
  *p = next;
}
