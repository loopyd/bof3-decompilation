#include "bof3/world/area00813_internal.h"
u8 findFreeRecord(void); /* @source 0x8019601C */

/* @source 0x801F4424
 * @behavior claims the front-end record slot selected by findFreeRecord,
 *           publishing that index in the scratchpad byte 0x1F800000; when the
 *           index is not 0xFF it marks the record's occupancy byte, sets the
 *           record byte 0x05 to 0x54 and stores the current work-entity index
 *           (the workRecordCursorState minus workRecordTable pointer difference) in record byte
 *           0x0B.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClaimFrontendSlot(void) {
  u8* scratch;
  u8 index;

  index = findFreeRecord();
  scratch = &scratchpadTypeFlagsTable;
  *scratch = index;
  if (index != 0xFF) {
    recordTable[*scratch].flags_00 = 1;
    recordTable[*scratch].unk_05 = 0x54;
    recordTable[*scratch].unk_0B = (u8)(workRecordCursorState - workRecordTable);
  }
}
