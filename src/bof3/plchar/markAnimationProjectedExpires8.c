#include "bof3/bof3.h"
#include "bof3/plchar/countdown_projected_cell_claim.h"

/* Scratchpad work-object pointer cell of the shared main executable. The
 * original re-reads the cell after the countdown store of the body and once
 * more for the closing step counter store, because a store through the pointer
 * may alias the cell itself, so the source keeps the named-symbol form and
 * evaluates it again at every access.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Movement offset tables of the shared main-executable data section: eight-byte
 * records holding the first-coordinate offset at 0x80181B94 and the
 * second-coordinate offset at 0x80181B98, selected by the active work area's
 * route byte at offset 0x08. The original scales that byte by eight once, which
 * is element index route * 2, and doubles each offset before it adds it, so both
 * bases stay their own symbol. This target's generated undefined_syms_auto.txt
 * binds both addresses.
 * @source 0x80181B94 @kind table
 */
extern s32 routeOffsetXTable[];
/* @source 0x80181B98 @kind table */
extern s32 routeOffsetYTable[];

/* Animation byte column of the shared work-record table, 34 records of 0x98
 * bytes based at 0x80146888: the byte at 0x801468FC is field 0x74 of a record,
 * the animation halfword low byte whose bit 0 this body raises for the record
 * that holds the projected position. The original multiplies the record slot by
 * 0x98 against this column base instead of adding a row offset to the table
 * base, so the column keeps an address-derived symbol of its own.
 * @source 0x801468FC @kind unknown
 */
extern u8 workRecordAnimationTable[];

/* Slot search of the shared EXE image, outside this payload: it answers the
 * signed slot of the first eligible 0x98-byte work record that holds the
 * supplied point at the supplied range, or -1 when no record does. The reader of
 * the answer and the range constant of the early-exit delay slot are the only
 * evidence for the third argument; the sll 16 plus sra 16 pair this body applies
 * to the answer fixes the signed byte result.
 */
extern s8 findProjectedWorkSlot(s32 x, s32 y, s32 range); /* @source 0x801BDE14 */

/* Record claim of this same payload, outside this lift: its prologue stores the
 * 0x28-byte frame, then sign-extends both arguments through `sll 16` plus
 * `sra 16`, so it takes the pair of signed 16-bit cells this body passes. It
 * asks the shared map-cell query readMapCellCode for the map code at that point
 * and the shared allocator findFreeRecord for a front-end record, reusing the
 * claim of this payload at 0x801D06E8, and answers a byte whose zero value is
 * the failure this body retries. The three call sites here are the only ones in
 * the payload, so the boundary follows the claim's own review rather than a
 * caller count.
 */
u8 claimSizeItemRecord(s16 x, s16 y);

/* Shared readiness helper of the shared EXE image, outside this payload. This
 * body calls it on every path and discards the returned byte. */
u8 stepActiveWorkSequence(void); /* @source 8014DAEC */

/* @source 0x801D0268
 * @behavior Overlay step of the front-end work object read through the
 *           scratchpad pointer cell 0x1F800044 and entered from outside this
 *           payload: the body address appears once in the payload's bytes, at
 *           word 0x801D09E0, which is entry 22 of the thirty-word handler run
 *           based at 0x801D0988, so it is the byte-2 step index 1 counted from
 *           that run's dispatcher base 0x801D09DC. It decrements the work
 *           object's countdown byte 0x0A and does nothing else while that byte
 *           stays nonzero. When it reaches zero the step projects the work
 *           position: the work words 0x34 and 0x38 are offset by the movement
 *           offsets of 0x80181B94 and 0x80181B98 selected by the route byte 0x08
 *           and doubled. It hands that pair to the slot search findProjectedWorkSlot
 *           with range 0 and, unless the search answers -1, raises bit 0 of the
 *           animation byte 0x74 of the found work record through the column base
 *           0x801468FC and the slot stride 0x98. It then claims a front-end
 *           record at the projected point through claimSizeItemRecord, passing the
 *           high half of each projected word: when that claim fails and the
 *           first word has a nonzero low half it retries one unit further on
 *           that axis, and when the retry also fails and the second word has a
 *           nonzero low half it retries one unit further on the second axis.
 *           The projected second word keeps a second live copy because the two
 *           cell halves claim the register that holds it, so the last retry test
 *           reads that copy and the source binds it to a variable of its own.
 *           Both paths then increment the step counter byte 0x02 through the
 *           scratchpad cell itself, and the body closes by running the shared
 *           readiness helper stepActiveWorkSequence on every path. It takes no arguments
 *           and returns nothing. The 0x30-byte frame keeps $ra at 0x28 and the
 *           six saved registers across the calls, the range constant is
 *           materialised in the delay slot of the branch that leaves the expiry
 *           path, and the increment of byte 0x02 issues before the jump to the
 *           shared call. The span at payload offset 0x1E68 matches the span at
 *           offset 0x694 of the plp012, plp015, plp016, plp025, plp026, plp034
 *           and plp056 overlays and the span at the handler offset of ten further
 *           plchar overlays byte for byte except for the three jal relocations of
 *           this payload's own claim, so those copies are evidence of one shared
 *           handler and not a lift of this target.
 * @status exact
 * @match 100.00
 * @residual none
 */
PLCHAR_DEFINE_COUNTDOWN_PROJECTED_CELL_CLAIM(
    markAnimationProjectedExpires8,
    D_1F800044, routeOffsetXTable, routeOffsetYTable, workRecordAnimationTable,
    findProjectedWorkSlot,
    claimSizeItemRecord,
    stepActiveWorkSequence)
