#include "bof3/bof3.h"

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. Row byte 0 is the claimed flag, row byte 1 the
 * entry state byte, row byte 5 the handler selector the target's own
 * seedHandler115Position row writes as 0x73, row byte 0x0B the marked flag the
 * exact claimRecordDistanceMarked family writes as 1, and the words at 0x34,
 * 0x38 and 0x3C the position pair and shifted distance cell.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];

/* Front-end record allocator of the shared main-executable data segment: it
 * answers the index of the next free 0x74-byte row at 0x80143FC8, or 0xFF when
 * every row is occupied. */
u8 findFreeRecord(void); /* @source 0x8019601C */

/* Distance helper of the shared main executable: it takes a signed 16.16 word
 * pair as its two coordinates and answers their distance as a halfword, which
 * this overlay promotes with a plain left shift and a 0x02000000 add.
 * @source 0x8015477C
 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F3AEC
 * @behavior Entry 2 of this overlay's handler pointer run at 0x801F4A30 - the
 *           word at 0x801F4A38 - claims up to two front-end records through the
 *           shared allocator findFreeRecord and seeds each 0x74-byte row at
 *           0x80143FC8. It masks the allocator answer to a byte and skips a row
 *           whose index reads 0xFF. The first row takes byte 0 = 1 (claimed),
 *           byte 1 = 1 (state), byte 5 = 0x73 (handler selector 115), byte 0x0B
 *           = 1 (marked), word 0x34 = 0x2E0000, word 0x38 = 0x1C0000 and word
 *           0x3C = (sampleMapHeight(row word 0x34, 0x1C0000) << 16) + 0x02000000,
 *           then its word 0x34 drops by 0x8000 to 0x2D8000. The second row takes
 *           the same values except word 0x34 = 0x2F0000 (dropping to 0x2E8000)
 *           and byte 0x0B = 0. Every distance call re-reads row word 0x34 from
 *           the row rather than reusing a staged constant, and the second
 *           0x74-byte row address is derived from that fresh allocator answer.
 *           It takes no arguments, returns nothing and its 0x20-byte frame
 *           keeps $ra at 0x18, $s1 (the shared 0xFF sentinel) at 0x14 and $s0
 *           (the row pointer) at 0x10 across the calls.
 *
 * Name evidence: the only word of this payload naming 0x801F3AEC is the pointer
 * word at 0x801F4A38, index 2 of the handler pointer run based at 0x801F4A30,
 * whose neighbours are requestResource40PerWork, seedHandler115Position
 * (0x801F3A64, which seeds one row with handler 0x73), seedHandler116Position
 * (0x801F3C1C, handler 0x74) and stateClearOverlayState. This body writes
 * handler 0x73 = 115 into both rows, so the existing target map spelling names
 * the pair it seeds; the 0x0B marker its first row sets is the flag the exact
 * claimRecordDistanceMarked family records for that row field.
 *
 * Shape evidence: the 304-byte span was compared byte for byte against every
 * binary under out/binaries and was found once only, at its own offset, so no
 * byte-identical twin exists and the clone lever is declined. The nearest
 * relatives are this target's raw rows seedHandler115Position (0x801F3A64) and
 * seedHandler116Position (0x801F3C1C), whose allocator test, 0x74 stride chain
 * and 0x34/0x38/0x3C seeding shape supplied the statement order and operand
 * forms, while every literal, row field and store of the two blocks comes from
 * this span's own bytes. Writing the second block's byte stores in the family
 * order record[0], record[5], record[1], record[0x0B] - the order the exact
 * statePendingWorldSetup seed blocks use - measured exact on the clean-C
 * sweep; the record[0], record[1], record[5] order left the constant 1 in $v0
 * after the word-0x34 reload and missed original instruction 51 ($v1 = 1).
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedHandler115PairMarked(void) {
  u8 index;
  u8* record;

  index = findFreeRecord();
  if (index != 0xFFu) {
    record = &recordTable[index * 0x74];
    record[0] = 1;
    record[1] = 1;
    record[5] = 0x73;
    record[0x0B] = 1;
    *(s32*)(record + 0x34) = 0x2E0000;
    *(s32*)(record + 0x38) = 0x1C0000;
    *(s32*)(record + 0x3C) =
        (sampleMapHeight(*(s32*)(record + 0x34), 0x1C0000) << 16) + 0x02000000;
    *(s32*)(record + 0x34) -= 0x8000;
  }
  index = findFreeRecord();
  if (index != 0xFFu) {
    record = &recordTable[index * 0x74];
    record[0] = 1;
    record[5] = 0x73;
    record[1] = 1;
    record[0x0B] = 0;
    *(s32*)(record + 0x34) = 0x2F0000;
    *(s32*)(record + 0x38) = 0x1C0000;
    *(s32*)(record + 0x3C) =
        (sampleMapHeight(*(s32*)(record + 0x34), 0x1C0000) << 16) + 0x02000000;
    *(s32*)(record + 0x34) -= 0x8000;
  }
}
