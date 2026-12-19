#include "bof3/battle/battle15_internal.h"

/* @behavior sets bit (arg0 & 0x1F) of the bitmask word battleFlagMaskTable[arg0 >> 5].
 * @source 0x800AD074
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSetIndexedBit(u16 bitIndex) {
  s32 bit_mask;

  bit_mask = 0x1F;
  battleFlagMaskTable[bitIndex >> 5] |= (1U << (bitIndex & bit_mask));
}
