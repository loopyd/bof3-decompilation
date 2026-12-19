#include "bof3/world/area02613_internal.h"

/* @source 0x801F3360
 * @behavior Claims the next free front-end record from the allocator
 *           findFreeRecord and, when the returned index is not 0xFF, marks the
 *           0x74-byte record it selects at 0x80143FC8 as occupied (byte 0x00
 *           set to 1), writes 0x33 into its byte 0x05, stores 0x70000 and
 *           0x68000 in its words 0x34/0x38, and stores the distance returned
 *           by sampleMapHeight for that word pair, scaled by 0x10000, in its word
 *           0x3C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimFrontEndRecord(void) {
  World00Area026Record* record;
  u8 index;

  index = findFreeRecord();
  if (index != 0xFF) {
    record = &recordTable[index];
    record->flags_00 = 1;
    record->unk_05 = 0x33;
    record->unk_34 = 0x70000;
    record->unk_38 = 0x68000;
    record->unk_3C = sampleMapHeight(record->unk_34, 0x68000) << 16;
  }
}
