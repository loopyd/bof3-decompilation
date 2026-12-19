#include "bof3/world/area03213_internal.h"

/* @source 0x801F3C18
 * @behavior Stores the free-record index returned by findFreeRecord into byte
 *           0x0B of the current work record published at the scratchpad cursor
 *           0x1F800044 and, when that byte is not 0xFF, marks the front-end
 *           record it selects at 0x80143FC8 as occupied (record byte 0x00 set
 *           to 1), writes 0x4F into the record byte 0x05, and stores the index
 *           of the current work record (the 0x80146884 minus 0x80146888
 *           pointer difference) in the record byte 0x0B.
 * @status exact
 * @match 100.00
 * @residual none
 */
void spawnEntryWorkLink(void) {
  u8 index;

  index = findFreeRecord();
  scratchpadWorkPointer[0xB] = index;
  if (scratchpadWorkPointer[0xB] != 0xFF) {
    recordTable[scratchpadWorkPointer[0xB]].flags_00 = 1;
    recordTable[scratchpadWorkPointer[0xB]].unk_05 = 0x4F;
    recordTable[scratchpadWorkPointer[0xB]].unk_0B =
        (u8)((World00Area032WorkRecord*)workRecordCursorState -
             (World00Area032WorkRecord*)workRecordTable);
  }
}
