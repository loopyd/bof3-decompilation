#include "bof3/world/area02713_internal.h"
u8 findFreeRecord(void); /* @source 0x8019601C */

/**
 * @source 0x801F3710
 * @behavior Claims the first free front-end record slot by marking its occupancy
 *           byte and storing 0x2F in the record's byte 0x05.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimRecordSlot(void) {
  World00Area027Record* record;
  u8 index;

  index = findFreeRecord();
  if (index != 0xFF) {
    record = &recordTable[index];
    record->flags_00 = 1;
    record->unk_05 = 0x2F;
  }
}
