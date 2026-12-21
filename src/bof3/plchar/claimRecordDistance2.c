#include "bof3/bof3.h"

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses every field through its own
 * absolute symbol, because the original re-materialises the base and adds the
 * scaled row offset for each access, so each field base stays separate.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* Row byte 1, the entry state byte the family selection tests compare with 1.
 * @source 0x80143FC9 @kind unknown
 */
extern u8 entryStateTable[];
/* Row byte 5, the entry handler selector, seeded here with 0x34.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[];
/* Row byte 0x0B, cleared by this body after the row is seeded.
 * @source 0x80143FD3 @kind unknown
 */
extern u8 D_80143FD3[];
/* Row word 0x34, the first coordinate of the seeded position pair.
 * @source 0x80143FFC @kind unknown
 */
extern u8 effectGridXCoordinates[];
/* Row word 0x38, the second coordinate of the seeded position pair.
 * @source 0x80144000 @kind unknown
 */
extern u8 effectGridYCoordinates[];
/* Row halfword 0x3E, the distance halfword the gate helpers read as a signed
 * reference.
 * @source 0x80144006 @kind unknown
 */
extern u8 entryHeightThresholdTable[];

/* Front-end record allocator of the shared main-executable data segment: it
 * answers the index of the next free 0x74-byte row at 0x80143FC8, or 0xFF when
 * every row is occupied. The original reaches it before it has touched any
 * argument register, so the incoming $a0-$a3 still travel through this call;
 * the byte-identical claim lifts of this family keep the no-argument form for
 * that reason.
 */
u8 findFreeRecord(void); /* @source 8019601C */

/* Distance helper of the shared main executable: it takes a signed 16.16 word
 * pair as its two coordinates and answers their distance as a halfword. The
 * original adds 0x100 to the answer with a plain 32-bit add and no widening or
 * masking, so this overlay sees a word return.
 * @source 0x8015477C
 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801CEF14
 * @behavior Claims one free front-end record and seeds it from a caller-supplied
 *           position pair. The body asks the shared allocator findFreeRecord for
 *           a row index, masks it to a byte and, unless that byte is 0xFF,
 *           scales it by the 0x74-byte row stride of the table at 0x80143FC8
 *           and seeds the row: occupancy byte 0 takes 1, handler selector byte
 *           5 takes 0x34, entry state byte 1 takes the caller state byte, row
 *           word 0x34 takes the first signed coordinate shifted left 16 and row
 *           word 0x38 takes the second the same way, so the pair lands in
 *           signed 16.16 form. It then re-reads row word 0x34, passes it with
 *           the shifted second coordinate to the shared distance helper
 *           sampleMapHeight, stores that answer plus 0x100 in row halfword 0x3E
 *           and clears row byte 0x0B. Nothing is returned and a full table
 *           leaves every row untouched. The three in-image call sites,
 *           0x801CED8C, 0x801CEE08 and 0x801CEE44, all sit in the claim body at
 *           0x801CED1C of this payload: the first and the third pass
 *           state 0 with unsigned argument copies and the second passes state 1
 *           with the sign-extended halves of its two arguments, and each
 *           ignores the result.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the row offset is kept in one saved
 * register built by the compiler's multiply-by-0x74 chain (sll 3, subu, sll 2,
 * addu, sll 2), whose first shift the compiler places in the delay slot of the
 * 0xFF test. The four byte stores are scheduled out of source order, so row
 * byte 5 and row word 0x34 land before row byte 1. The distance call re-reads
 * row word 0x34 from the table instead of reusing the stored value, and the
 * shifted second coordinate is computed once for both the row store and the
 * call. The 228-byte body is byte-identical to the exact plp015/00 source of
 * the same function at the same address
 * (claimFrontEndRecordHandler34FromPositionPairStoreStateDistanceAndClearRowByteBPlcharPlp01500_801CEF14),
 * compared by payload bytes (md5 of the two spans
 * 0cc0a8414c8b37fd15d7f2110f179bab) rather than read from its metadata, and
 * this body was transcribed from that source. The in-target mirror at
 * 0x801D0158 stores distance plus 0x200 and writes row byte 0x0B instead of
 * clearing it.
 */
void claimRecordDistance(
    u8 state, s16 x, s16 y) {
  u32 row;
  u8 index;

  index = findFreeRecord();
  if (index != 0xFFu) {
    row = (u32)index * 0x74u;
    recordTable[row] = 1;
    entryStateTable[row] = state;
    frontEntryHandlerState[row] = 0x34;
    *(s32*)(effectGridXCoordinates + row) = x << 16;
    *(s32*)(effectGridYCoordinates + row) = y << 16;
    *(s16*)(entryHeightThresholdTable + row) =
        sampleMapHeight(*(s32*)(effectGridXCoordinates + row), y << 16) + 0x100;
    D_80143FD3[row] = 0;
  }
}
