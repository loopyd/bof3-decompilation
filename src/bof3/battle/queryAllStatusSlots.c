#include "bof3/battle/battle15_internal.h"

/* @behavior Tests whether all ten status slots for a battle entry are nonzero.
 * @source 0x800AA8A4
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 queryAllStatusSlots(u8 entry)
{
  u8 slot;

  slot = 0;
  while (slot < 10) {
    if (battlerStatusSlotTable[entry].slots[slot] == 0) {
      return 0;
    }
    slot++;
  }
  return 1;
}
