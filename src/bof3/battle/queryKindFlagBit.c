#include "bof3/battle/battle15_internal.h"

/* @behavior Tests a specific bit in the bitmask array at kindFlagMaskTable.
 * Extracts bit index from arg0 and tests it.
 * @source 0x800AA874
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 queryKindFlagBit(u32 bitIndex) {
  bitIndex &= 0xFF;
  return (*(u32 *)((u8 *)kindFlagMaskTable + ((bitIndex >> 5) * 4)) & (1 << (bitIndex & 0x1F))) != 0;
}
