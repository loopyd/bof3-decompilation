#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell of the shared main executable. This body
 * reads the cell once, in its first statement, and keeps the pointer in a
 * register across both shared calls, so the cell has no later access here.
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
 * and tests it against -1. */
extern s8 findProjectedWorkSlot(s32 x, s32 y, s32 range); /* @source 0x801BDE14 */

/* Map code probe of the shared EXE image, outside this payload: it answers the
 * one-byte code of the map cell at the supplied signed column and row. This body
 * asks for the projected cell and for the two cells one unit further on, and
 * compares each answer with the code 0xF2. The cell offsets are signed
 * sixteen-bit values, so the original converts each retry index to that width. */
extern u8 readMapCellCode(s16 col, s16 row); /* @source 0x80166CB0 */

/* @source 0x801CFD20
 * @behavior Handler of the front-end work object read through the scratchpad
 *           pointer cell 0x1F800044, reached only from func_801CF470 in this
 *           payload, which calls it at 0x801CF4A0 with the work route byte 0x08
 *           moved back by one inside the eight-entry window and again at
 *           0x801CF4D0 with that byte moved forward by two, and no word of the
 *           payload holds its address: it projects the work position by adding
 *           the doubled movement offsets of 0x80181B94 and 0x80181B98 selected
 *           by the work route byte 0x08 to the work words 0x34 and 0x38. It
 *           hands that pair to the slot search findProjectedWorkSlot at range 0 and
 *           starts its answer at one when the search reports any slot rather
 *           than -1. It then probes the map code of the projected cell through
 *           readMapCellCode: the cell itself always, the cell one column further
 *           whenever the low half of the first projected word is nonzero, and
 *           the cell one row further whenever the low half of the second
 *           projected word is nonzero, each probe raising the answer to one when
 *           the code reads 0xF2. It returns that answer as an unsigned byte and
 *           takes no arguments. The caller masks the returned byte and branches
 *           away while it is nonzero as it steps the work route. The 0x30-byte
 *           frame keeps $ra at 0x28 and the six saved registers across the four
 *           shared calls, and the range constant is materialised before the
 *           projection tables are read. The 0x134-byte span is byte-identical,
 *           word for word, to the exact lifts of this body at 0x801CEFF8 of the
 *           plp012 overlay and at 0x801CF724 of the plp27a overlay, so the
 *           statement order, operand forms and declaration style here follow
 *           those bodies.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 checkProjectedMapCode(
    void) {
  u8* work;
  u8 route;
  s32 x;
  s32 y;
  u8 hit;

  work = D_1F800044;
  route = work[0x08];
  x = *(s32*)(work + 0x34) + routeOffsetXTable[route * 2] * 2;
  y = *(s32*)(work + 0x38) + routeOffsetYTable[route * 2] * 2;
  hit = (findProjectedWorkSlot(x, y, 0) != -1);
  if ((readMapCellCode(x >> 16, y >> 16) & 0xFF) == 0xF2) {
    hit = 1;
  }
  if ((x & 0xFFFF) != 0) {
    if ((readMapCellCode((x >> 16) + 1, y >> 16) & 0xFF) == 0xF2) {
      hit = 1;
    }
  }
  if ((y & 0xFFFF) != 0) {
    if ((readMapCellCode(x >> 16, (y >> 16) + 1) & 0xFF) == 0xF2) {
      hit = 1;
    }
  }
  return hit;
}
