#include "bof3/world/area03213_internal.h"

/* @source 0x801F3D28
 * @behavior Stores the free-record index returned by findFreeRecord into byte
 *           0x0B of the current work record published at the scratchpad cursor
 *           0x1F800044 and, when that byte is not 0xFF, marks the front-end
 *           record it selects at 0x80143FC8 as occupied (record byte 0x00 set
 *           to 1) and writes 0x4E into the record byte 0x05.
 * @status exact
 * @match 100.00
 * @residual none
 */
void spawnEntryKindTag(void) {
  u8 index;

  index = findFreeRecord();
  scratchpadWorkPointer[0xB] = index;
  if (scratchpadWorkPointer[0xB] != 0xFF) {
    recordTable[scratchpadWorkPointer[0xB]].flags_00 = 1;
    recordTable[scratchpadWorkPointer[0xB]].unk_05 = 0x4E;
  }
}
