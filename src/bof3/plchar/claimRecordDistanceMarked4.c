#include "bof3/bof3.h"

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses every field through its own
 * absolute symbol, because the original re-materialises the base and adds the
 * scaled row offset for each access, so each field base stays separate.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* Row byte 1, the entry state byte the family selection tests compare with 1;
 * this body seeds it from its first argument.
 * @source 0x80143FC9 @kind unknown
 */
extern u8 entryStateTable[];
/* Row byte 5, the entry handler selector seeded with 0x34.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[];
/* Row byte 0x0B, written 1 after the row is seeded. The other claim bodies of
 * this family clear it instead, so its role is not established.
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
 * original adds 0x200 to the answer with a plain 32-bit add and no widening or
 * masking, so this overlay sees a word return.
 * @source 0x8015477C
 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801D0158
 * @behavior Claims one free front-end record and seeds it from a
 *           caller-supplied position pair. The body asks the shared allocator
 *           findFreeRecord for a row index, masks it to a byte and, unless that
 *           byte is 0xFF, scales it by the 0x74-byte row stride and seeds the
 *           row at 0x80143FC8: row byte 0 takes 1, the occupancy flag, row byte
 *           5 takes the handler selector 0x34, row byte 1 takes the caller's
 *           state byte, row word 0x34 takes the first signed coordinate shifted
 *           left 16 and row word 0x38 takes the second the same way, so the pair
 *           lands in signed 16.16 form. It then re-reads row word 0x34 and
 *           passes it with the shifted second coordinate to the shared distance
 *           helper sampleMapHeight, storing that answer plus 0x200 in row
 *           halfword 0x3E, and finally writes 1 into row byte 0x0B. Nothing is
 *           returned and a full table leaves every row untouched. The five
 *           in-image call sites all sit in the still-`asm` body func_801CFF4C of
 *           this payload at 0x801CFFB4, 0x801CFFDC, 0x801D000C, 0x801D003C and
 *           0x801D00D8; each seeds the state byte with a small code (0, 4, 0, 3
 *           and 2 respectively), passes the sign-extended halves of that body's
 *           own first two arguments as the position pair, and also fills $a3
 *           with a masked byte this body never reads, so the caller's fourth
 *           argument has no role here and the parameter list stays three wide.
 *           Every call site ignores the result. The roles of row byte 0x0B, of
 *           the +0x200 bias and of the state codes are not established, so the
 *           name and this block describe the effect only.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the row offset is kept in one saved
 * register built by the compiler's multiply-by-0x74 chain (sll 3, subu, sll 2,
 * addu, sll 2), whose first shift the compiler places in the delay slot of the
 * 0xFF test. The literal 1 is shared by the occupancy byte and the trailing row
 * byte 0x0B and survives the distance call in its own saved register, so the
 * body needs five saved registers ($s0 row, $s1 the constant, $s2 the state
 * byte, $s3 the first coordinate, $s4 the second). Which of the state byte and
 * the first coordinate takes the lower of those registers follows the order in
 * which the source mentions them: writing row byte 0, then row byte 5, then row
 * byte 1 before the two coordinate words reproduces the original's $s2 state
 * byte and $s3 first coordinate, while moving the state-byte store after the
 * first coordinate word merged the state byte and the constant onto one register
 * and lost the fifth save. The distance call re-reads row word 0x34 from the
 * table instead of reusing the stored value, and that reload sits before the row
 * byte 0 and row byte 1 stores in the original, so the shifted second coordinate
 * is computed once for both its row store and the call. The 236-byte body is
 * byte-identical to the exact plp016/00 lift at 0x801CFF30, the exact plp026/00
 * lift at 0x801D0354 and the plp267/00 bytes at 0x801CF62C, compared by payload
 * bytes (md5 of the four spans ac3382afc2fe4699cf3a8fcfb8757135) rather than
 * read from metadata, and the shape was seeded from the plp026/00 lift.
 */
void claimRecordDistanceMarked(
    u8 state, s16 x, s16 y) {
  u32 row;
  u8 index;

  index = findFreeRecord();
  if (index != 0xFFu) {
    row = (u32)index * 0x74u;
    recordTable[row] = 1;
    frontEntryHandlerState[row] = 0x34;
    entryStateTable[row] = state;
    *(s32*)(effectGridXCoordinates + row) = x << 16;
    *(s32*)(effectGridYCoordinates + row) = y << 16;
    *(s16*)(entryHeightThresholdTable + row) =
        sampleMapHeight(*(s32*)(effectGridXCoordinates + row), y << 16) + 0x200;
    D_80143FD3[row] = 1;
  }
}
