#include "bof3/world/area03213_internal.h"
u8 findFreeRecord(void); /* @source 0x8019601C */

/* @source 0x801F3A78
 * @behavior Copies the work record published at the scratchpad cursor
 *           0x1F800044 into the front-end record table at 0x80143FC8: stores
 *           the free-record index returned by findFreeRecord into cursor byte
 *           0x0B and, when that byte is not 0xFF, marks the selected 0x74-byte
 *           record occupied (byte 0x00 set to 1), writes 0x50 into its byte
 *           0x05 and 0x78 into its byte 0x09, copies cursor byte 0x08 into
 *           record byte 0x06, and copies the cursor words at 0x34, 0x38 and
 *           0x3C into the same record words, adding 0x4000 to the 0x38 word
 *           and 0x1000000 to the 0x3C word.
 * @status exact
 * @match 100.00
 * @residual none
 */
void spawnEntryQuarterTurn(void) {
  u8 index;
  u8* cursor;

  index = findFreeRecord();
  scratchpadWorkPointer[0xB] = index;
  if (scratchpadWorkPointer[0xB] != 0xFF) {
    recordTable[scratchpadWorkPointer[0xB]].flags_00 = 1;
    recordTable[scratchpadWorkPointer[0xB]].unk_05 = 0x50;
    recordTable[scratchpadWorkPointer[0xB]].unk_06 = scratchpadWorkPointer[8];
    cursor = scratchpadWorkPointer;
    recordTable[cursor[0xB]].unk_34 = *(s32*)(cursor + 0x34);
    recordTable[cursor[0xB]].unk_38 = *(s32*)(cursor + 0x38) + 0x4000;
    recordTable[cursor[0xB]].unk_3C = *(s32*)(cursor + 0x3C) + 0x1000000;
    recordTable[cursor[0xB]].unk_09 = 0x78;
  }
}
