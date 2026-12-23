#include "bof3/battle/battle15_internal.h"

/* @source 0x8009C8AC
 * @behavior Rejects an inert current battler (+0xF8). In mode 4, accepts any
 * overlap with the selection kind mask. Otherwise requires mode 1, an index
 * below 3 and no 0x100 bit before testing the battler kind mask.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 checkBattlerMaskPresent(u16 required_mask) {
  u16 mask = required_mask;
  u16 result;
  u32 index;

  if (FIELD_REF(s16, g_BtlCurrentBattler, 0xF8u) == 0) {
    goto absent;
  }
  if (battleState == 4) {
    result = selectionKindMaskTable[battleStateCode].mask & required_mask;
    if (result != 0) {
      return 1;
    }
  }
  if (battleState != 1) {
    return 0;
  }
  /* Non-volatile view of the same byte: the original loads it once and uses the
   * zero-extended value directly in the 0x140-stride index, which the declared
   * volatile read cannot reproduce (it forces `lbu` + `andi`). */
  index = *(u8*)&actingBattlerWorkIndex;
  if (index >= 3) {
    return 0;
  }
  if ((mask & 0x100) != 0) {
    return 0;
  }
  if ((battlerKindMaskTable[battlerKindTable[index * 320] * 24] & mask) == 0) {
    goto absent;
  }
  return 1;
absent:
  return 0;
}
