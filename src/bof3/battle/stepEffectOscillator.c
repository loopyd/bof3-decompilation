#include "bof3/battle/battle03_internal.h"

/* @behavior Steps the oscillating factor byte 0x80146308 by two toward the
 * opposite bound: a value above 0x1E sets the direction latch 0x80146304 and a
 * zero value clears it, so the byte ramps up to 0x20 and back down to zero.
 * stateEnemySelectionEffect and updateSelectionEffectFactor copy the factor
 * to offsets +0x02 through +0x04 of the 12-byte D_80145BD4 records.
 * @source 0x801DD800
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepEffectOscillator(void) {
  u8* p;
  int value;
  u16 fallingBase;
  u8 next;

  p = &selectionEffectFactor;
  value = *p;
  if ((u8)value > 0x1Eu) {
    selectionEffectFalling = 1u;
  }
  fallingBase = value;
  if ((u8)value == 0u) {
    selectionEffectFalling = 0u;
  }
  next = selectionEffectFalling == 1u ? (u8)(fallingBase - 2) : (u8)(value + 2);
  *p = next;
}
