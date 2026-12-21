#include "bof3/bof3.h"

extern u8* D_1F800044;
/* @source 0x80143FC8 @kind table */
extern u8 recordTable[];

s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
u8 findFreeRecord(void); /* @source 0x8019601C */

/* @source 0x801F7554
 * @behavior Overlay step handler reached only indirectly (the overlay's
 * work-byte-1 handler table word 4 at 0x801FD5B8 holds its address): it reads
 * the work object published at scratchpad pointer cell 0x1F800044 and, while
 * the low nibble of that object's word at offset 0x0C is zero, claims a
 * front-end record through findFreeRecord: unless that index reads 0xFF it takes
 * row (index * 0x74) of the 0x74-byte front-end record table at 0x80143FC8,
 * sets byte 0 to 1 and byte 5 to 0x26, copies the work object's words at 0x34
 * and 0x38 into the record's words at 0x34 and 0x38, and stores the shared
 * distance helper sampleMapHeight's answer for those two coordinates, shifted
 * left 16, into the record word at 0x3C. Every frame after that claim it
 * re-reads the pointer cell, decrements the object's signed word at offset 0x0C
 * by one, stores the new value, and once that value reaches zero increments the
 * object's unsigned byte at offset 0x01, which indexes the handler table. It
 * takes no arguments and returns nothing; the 0x18-byte frame keeps $ra and $s0
 * (the record pointer) across the calls, and the pointer cell is re-read after
 * the index call and once more for the decrement. Its 236 bytes were written
 * from the record-table statement shape of the exact sibling
 * claimWorkRecordSlots (0x801F7E6C) - the `&recordTable[index * 0x74]` row
 * spelling, byte stores and 0x34/0x38 word copies - and the work-object
 * countdown shape of renderCursorTickProgress (0x801F745C), with this span's
 * own nibble guard, record bytes 1 and 0x26, distance conversion and the 0x0C/1
 * countdown from its own bytes. The name is this target's existing map row for
 * the address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedCountdownPositionRecord(void) {
  u8* work;
  u8* record;
  u8 index;
  s32 progress;

  if ((*(s32*)(D_1F800044 + 0x0c) & 0xF) == 0) {
    index = findFreeRecord();
    if (index != 0xFFu) {
      record = &recordTable[index * 0x74];
      record[0] = 1;
      record[5] = 0x26;
      work = D_1F800044;
      *(s32*)(record + 0x34) = *(s32*)(work + 0x34);
      *(s32*)(record + 0x38) = *(s32*)(work + 0x38);
      *(s32*)(record + 0x3c) = sampleMapHeight(*(s32*)(work + 0x34),
          *(s32*)(work + 0x38)) << 16;
    }
  }
  work = D_1F800044;
  progress = *(s32*)(work + 0x0c) - 1;
  *(s32*)(work + 0x0c) = progress;
  if (progress == 0) {
    work[1]++;
  }
}
