#include "bof3/bof3.h"

/* Front-end record table of the shared main executable: 0x74-byte rows based
 * at 0x80143FC8. The original re-materialises the `%hi` half of each field's
 * own symbol and adds the scaled row offset in place, so this body declares
 * every field base it writes separately and indexes each with one shared
 * offset. Only the written fields are declared.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[]; /* @source 0x80143FC8 */
/* Row byte 0x05, the handler selector of this record family; this body seeds
 * the selector 0xA6 three times.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD */
/* Row byte 0x06, seeded with 1, 0 and 2 in the three claims. Its role is not
 * established in this payload, so it stays described by offset and value.
 * @source 0x80143FCE @kind unknown
 */
extern u8 D_80143FCE[];
/* Row byte 0x07, seeded with the slot of the current work record measured
 * against the 0x98-byte record table at 0x80146888.
 * @source 0x80143FCF @kind unknown
 */
extern u8 entryLimitTable[]; /* @source 0x80143FCF */

/* Work-record pointer cell of the shared main executable: 0x80146884 publishes
 * the pointer to the current one of the 0x98-byte records at 0x80146888.
 * @source 0x80146884 @kind data
 */
extern u8* workRecordCursorState; /* @source 0x80146884 */
/* Shared work-record table of the shared main executable, 0x98 bytes per
 * record. This body uses the base only, as the anchor of the byte difference
 * the pointer cell above is measured against.
 * @source 0x80146888 @kind data
 */
extern u8 workRecordTable[]; /* @source 0x80146888 */

/* Front-end record allocator of the shared main executable: answers the index
 * of the next free 0x74-byte row of the table at 0x80143FC8, or 0xFF when every
 * row is occupied. */
u8 findFreeRecord(void); /* @source 0x8019601C */

/* @source 0x801F319C
 * @behavior Handler entry 5 of the thirteen-word code-pointer run at
 *           0x801F4268 inside the reviewed textbin row stateHandlerData, so no jal in
 *           this payload names it. It asks the shared front-end record
 *           allocator findFreeRecord for a free 0x74-byte row of the table at
 *           0x80143FC8 three times in succession. Each time the returned index
 *           is not the 0xFF table-full answer it seeds the row that index
 *           selects with, in this store order, the occupancy flag 1 at row byte
 *           0x00, the handler selector 0xA6 at row byte 0x05, row byte 0x06 =
 *           1 in the first claim, 0 in the second and 2 in the third, and row
 *           byte 0x07 with the current work record's slot: the pointer cell
 *           0x80146884 minus the table base 0x80146888, expanded by the
 *           compiler as the reciprocal of the 0x98-byte stride (0x98 * 0x1B *
 *           0x1FF * 0x40001 is 2^39 - 8, so negating that product and shifting
 *           it right by three sign-filling bits answers the slot), stored as
 *           its low byte. A full table leaves that row untouched and the
 *           function still makes the remaining claims. Takes no arguments and
 *           returns nothing; the 0x18-byte frame keeps $ra at 0x14 and $s0 at
 *           0x10, the saved register holding the 0xFF sentinel across the three
 *           calls. No consumer of selector 0xA6 exists inside this payload, so
 *           it stays described by value.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the 0x74 row scale is the compiler's
 * sll 3 / subu / sll 2 / addu / sll 2 expansion with its first shift in the
 * 0xFF test delay slot, and the slot byte repeats the exact value expansion
 * already proven by the exact stateClaimUiBlocks lift at emi/world04/area171/13
 * 0x801F3650. Declaring the row offset at block scope in each of the three
 * claims reproduces the original register web, with the masked index in $v0 and
 * the whole scale chain accumulated in $a0; one function-scope offset local
 * measured 102/123 instructions.
 */
void claimFrontEndRecords(
    void) {
  u8 index;

  index = findFreeRecord();
  if (index != 0xffu) {
    u32 offset;

    offset = (u32)index * 0x74u;
    recordTable[offset] = 1u;
    frontEntryHandlerState[offset] = 0xa6u;
    D_80143FCE[offset] = 1u;
    entryLimitTable[offset] =
        (u8)(-(s32)(((u32)workRecordCursorState - (u32)workRecordTable) * 27 * 511 * 0x40001) >>
             3);
  }
  index = findFreeRecord();
  if (index != 0xffu) {
    u32 offset;

    offset = (u32)index * 0x74u;
    recordTable[offset] = 1u;
    frontEntryHandlerState[offset] = 0xa6u;
    D_80143FCE[offset] = 0u;
    entryLimitTable[offset] =
        (u8)(-(s32)(((u32)workRecordCursorState - (u32)workRecordTable) * 27 * 511 * 0x40001) >>
             3);
  }
  index = findFreeRecord();
  if (index != 0xffu) {
    u32 offset;

    offset = (u32)index * 0x74u;
    recordTable[offset] = 1u;
    frontEntryHandlerState[offset] = 0xa6u;
    D_80143FCE[offset] = 2u;
    entryLimitTable[offset] =
        (u8)(-(s32)(((u32)workRecordCursorState - (u32)workRecordTable) * 27 * 511 * 0x40001) >>
             3);
  }
}
