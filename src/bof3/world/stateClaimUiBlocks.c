#include "bof3/bof3.h"

/* Front-end record table of the shared main executable: 0x74-byte rows based at
 * 0x80143FC8. The original re-materialises the `%hi` half of each field's own
 * symbol and adds the scaled row offset in place, so this body declares every
 * field base it writes separately and indexes each with one shared offset.
 * Only the written fields are declared.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[]; /* @source 0x80143FC8 */
/* Row byte 0x05, the handler selector of this record family; this body seeds
 * 0x92.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD */
/* Row byte 0x29, seeded with 6. Its role is not established in this payload,
 * so it stays described by offset and value.
 * @source 0x80143FF1 @kind unknown
 */
extern u8 entryTagTable[]; /* @source 0x80143FF1 */
/* Row halfword 0x2E, seeded with 0. The sibling handler seeder of
 * emi/world04/area197/13 at 0x801F4050 copies this halfword from the work
 * record at the same offset instead.
 * @source 0x80143FF6 @kind unknown
 */
extern u16 D_80143FF6[];
/* Row halfword 0x30, seeded with -0x1E; the second halfword of the pair whose
 * role is not established in this payload.
 * @source 0x80143FF8 @kind unknown
 */
extern u8 D_80143FF8[];
/* Row byte 0x0B, the index of the current work record.
 * @source 0x80143FD3 @kind unknown
 */
extern u8 D_80143FD3[];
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

/* Shared world-marker queue: the sibling world targets declare the same
 * prototype (it is absent from the shipped headers), and this payload's
 * generated undefined_funcs_auto.txt row binds the address.
 * @source 0x801A4BC0 @kind function */
extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F3650
 * @behavior Overlay handler reached as entry 2 of the code-pointer run at
 *           0x801F4138, whose words are 0x801F34F8, 0x801F3558 and this
 *           address, so no jal of this payload names it. Claims one free
 *           front-end record through the shared allocator findFreeRecord:
 *           0xFF means every row is occupied and leaves the table untouched,
 *           and any other value seeds the 0x74-byte row it selects at
 *           0x80143FC8, in this store order - occupancy 1 at row byte 0x00, the
 *           handler selector 0x92 at row byte 0x05, the signed halfword -0x1E
 *           at row halfword 0x30, 6 at row byte 0x29, zero at row halfword
 *           0x2E, and the index of the current work record at row byte 0x0B.
 *           That last value is the slot of the 0x98-byte work record the
 *           pointer cell 0x80146884 holds, measured as a byte difference
 *           against the table base 0x80146888: the original multiplies the
 *           difference by 0x1B, 0x1FF and 0x40001 - the expansion of the
 *           reciprocal of the stride, since 0x98 * 0x1B * 0x1FF * 0x40001 is
 *           2^39 - 8 - negates the wrapped product and shifts it right by three
 *           with a sign-filling shift, which answers the slot for every slot of
 *           the table. Every path then queues the same four shared UI elements
 *           through func_801A4BC0: (2, 0x21, 0x89), (2, 0x22, 0x89),
 *           (3, 0x21, 0x89) and (3, 0x22, 0x89). Takes no arguments and returns
 *           nothing; the 0x18-byte frame only keeps $ra at 0x10 across the
 *           allocator call.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the first 0xC4 bytes of this span are
 * byte-identical to the head of claimIndexedRecord of emi/world04/area197/13
 * at 0x801F4050, proven by a payload byte comparison, so that exact lift
 * supplies the statement order, row-offset local, field declarations and
 * statement spelling of the head; this span's own tail supplies the four
 * marker calls with this area's literals 2, 3, 0x21, 0x22 and 0x89. The head
 * is relocation-different (different function code and no return there), so it
 * is shape evidence only and not clone eligibility.
 */
void stateClaimUiBlocks(void) {
  u8 index;
  u32 offset;

  index = findFreeRecord();
  if (index != 0xffu) {
    offset = (u32)index * 0x74u;
    recordTable[offset] = 1u;
    frontEntryHandlerState[offset] = 0x92u;
    *(s16*)(D_80143FF8 + offset) = -0x1e;
    entryTagTable[offset] = 6u;
    D_80143FF6[offset / sizeof(u16)] = 0u;
    D_80143FD3[offset] =
        (u8)(-(s32)(((u32)workRecordCursorState - (u32)workRecordTable) * 27 * 511 * 0x40001) >>
             3);
  }
  func_801A4BC0(2, 0x21, 0x89);
  func_801A4BC0(2, 0x22, 0x89);
  func_801A4BC0(3, 0x21, 0x89);
  func_801A4BC0(3, 0x22, 0x89);
}
