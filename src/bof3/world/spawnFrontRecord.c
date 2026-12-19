#include "bof3/world/area02813_internal.h"

/* @source 0x801F3424
 * @behavior Claims the next free front-end record from the allocator
 *           findFreeRecord and, when the returned index is not 0xFF, marks the
 *           0x74-byte record it selects at 0x80143FC8 as occupied (byte 0x00
 *           set to 1), writes 0x40 into its byte 0x05, stores 0x150000 and
 *           0x5B0000 in its words 0x34/0x38, and stores the distance returned
 *           by sampleMapHeight for that word pair, scaled by 0x10000, in its word
 *           0x3C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void spawnFrontRecord(void) {
  World00Area028Record* record;
  u8 index;

  index = findFreeRecord();
  if (index != 0xFF) {
    record = &recordTable[index];
    record->flags_00 = 1;
    record->unk_05 = 0x40;
    record->unk_34 = 0x150000;
    record->unk_38 = 0x5B0000;
    record->unk_3C = sampleMapHeight(record->unk_34, 0x5B0000) << 16;
  }
}
