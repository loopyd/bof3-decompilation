#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell of the shared main executable. This body
 * reads the cell once, in its first statement, and keeps the pointer in a
 * register across all four shared calls, so the cell has no later access here.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Movement offset tables of the shared main-executable data section: eight-byte
 * records holding the first-coordinate offset at 0x80181B94 and the
 * second-coordinate offset at 0x80181B98, selected by the active work area's
 * route byte at offset 0x08. The original scales that byte by eight once, which
 * is element index route * 2, and doubles each offset before it adds it, so both
 * bases stay their own symbol.
 * @source 0x80181B94 @kind table
 */
extern s32 routeOffsetXTable[];
/* @source 0x80181B98 @kind table */
extern s32 routeOffsetYTable[];

/* Slot search of the shared EXE image, outside this payload: it answers the
 * signed slot of the first eligible work record that holds the supplied point at
 * the supplied range, or -1 when no record does. This body passes range 0 and
 * turns the answer into a flag, so the original sign-extends the returned byte
 * and tests it against -1. The lift at 0x801CE7B8 of this payload declares the
 * same prototype.
 */
extern s8 findProjectedWorkSlot(s32 x, s32 y, s32 range); /* @source 0x801BDE14 */

/* Test of the shared EXE image, outside this payload, that takes no arguments
 * and answers a signed byte the body tests against -1 the same way the slot
 * search is tested. No lifted body in this repository names it, so the role
 * stays address-anchored; the original sets up no argument register for this
 * call, which is why the prototype takes none. The lift at 0x801CE7B8 of this
 * payload declares the same prototype.
 */
s8 func_801B5AE4(void);

/* Map code probe of the shared EXE image, outside this payload: it answers the
 * one-byte code of the map cell at the supplied signed column and row. This body
 * asks for the projected cell and for the two cells one unit further on, and
 * compares each answer with the code run 0xF0, 0xF1, 0xF4, 0xF6, 0xF7. The cell
 * offsets are signed sixteen-bit values, so the original converts each retry
 * index to that width. No other lifted body of this payload declares this
 * prototype, so the argument widths here are this body's own evidence: the two
 * signed halves of the projected position, each retry widened by one before the
 * call re-narrows it.
 */
extern u8 readMapCellCode(s16 col, s16 row); /* @source 0x80166CB0 */

/* Clone dry-run: this 0x1A4-byte span holds 105 words and compared byte for byte
 * equal to the original bytes of the exact lifts at plp349 0x801CF184, plp016
 * 0x801D02A0, plp034 0x801CFEAC, plp056 0x801D04C8, plp267 0x801CF99C and
 * plp567 0x801CF7A0, and to the still-unlifted copies at plp026 0x801D06C4 and
 * plp467 0x801CF3C0, so the statement order, the single pointer-cell load and
 * the declaration style carry over with this payload's own name and address.
 */
/* @source 0x801CF1A4
 * @behavior Step test of the front-end work object read through the scratchpad
 *           pointer cell 0x1F800044, run by this payload's work byte 3 == 0 step
 *           at 0x801CE6B8 from the two plain `jal` sites 0x801CE6E0 and
 *           0x801CE710, each time with nothing set up in the argument registers
 *           and each time reading the answer as an unsigned byte. No
 *           code-pointer word of this payload holds its address: the two jal
 *           words are its only in-image occurrences. It projects the work
 *           position by adding the doubled movement offsets of 0x80181B94 and
 *           0x80181B98, selected by the work route byte 0x08, to the work words
 *           0x34 and 0x38, and hands that pair to the slot search findProjectedWorkSlot
 *           at range 0, so the answer starts at one when the search reports any
 *           slot rather than -1. The no-argument test func_801B5AE4 raises that
 *           answer to one again when it reports anything other than -1. The body
 *           then probes the map code of the projected cell through
 *           readMapCellCode and raises the answer to one when a code reads 0xF0,
 *           0xF1, 0xF4, 0xF6 or 0xF7: the projected cell always, the cell one
 *           column further whenever the low half of the first projected word is
 *           nonzero, and the cell one row further whenever the low half of the
 *           second projected word is nonzero. The source spells that code run as
 *           five equalities and the original folds them into three tests,
 *           (code + 0x10) & 0xFF below 2, the code byte 0xF4 alone and
 *           (code + 0xA) & 0xFF below 2. It returns that answer as an unsigned
 *           byte and takes no arguments, and the 0x20-byte frame keeps $ra at
 *           0x1C and $s2, $s1 and $s0 at 0x18, 0x14 and 0x10 across the four
 *           calls, with the range constant 0 materialised before the projection
 *           tables are read. The roles of the map codes, of the work-record slot
 *           search and of the helper test are not established, so those stay
 *           address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 checkProjectedMapCodes(
    void) {
  u8* work;
  u8 route;
  s32 x;
  s32 y;
  u8 code;
  u8 hit;

  work = D_1F800044;
  route = work[0x08];
  x = *(s32*)(work + 0x34) + routeOffsetXTable[route * 2] * 2;
  y = *(s32*)(work + 0x38) + routeOffsetYTable[route * 2] * 2;
  hit = (findProjectedWorkSlot(x, y, 0) != -1);
  if (func_801B5AE4() != -1) {
    hit = 1;
  }
  code = readMapCellCode(x >> 16, y >> 16);
  if (code == 0xF0 || code == 0xF1 || code == 0xF4 || code == 0xF6 ||
      code == 0xF7) {
    hit = 1;
  }
  if ((x & 0xFFFF) != 0) {
    code = readMapCellCode((x >> 16) + 1, y >> 16);
    if (code == 0xF0 || code == 0xF1 || code == 0xF4 || code == 0xF6 ||
        code == 0xF7) {
      hit = 1;
    }
  }
  if ((y & 0xFFFF) != 0) {
    code = readMapCellCode(x >> 16, (y >> 16) + 1);
    if (code == 0xF0 || code == 0xF1 || code == 0xF4 || code == 0xF6 ||
        code == 0xF7) {
      hit = 1;
    }
  }
  return hit;
}
