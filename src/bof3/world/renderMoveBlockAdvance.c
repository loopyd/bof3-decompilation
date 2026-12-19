#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler keep that base in a saved register across
 * the call and load through offset zero instead, which costs the frame slot.
 * @source 0x1F800044 @kind data
 */
extern u8* workRecordCursor1F800044;

/* Two-frame draw-move column table at 0x801F4E6C: read with the work record's
 * byte +0x09 halved, so each entry covers two frames of this handler's
 * five-tick cycle. It sits four bytes before the three-frame table 0x801F4E70
 * that the sibling handler at 0x801F40B4 divides by three, which in turn sits
 * four bytes before the two-frame table 0x801F4E74 that the sibling handler at
 * 0x801F4148 halves.
 * @source 0x801F4E6C @kind table
 */
extern u8 moveBlockAdvanceColumn[];

/* Draw-move emitter at 0x801F41F0, shared by this overlay's three move-block
 * handlers. Its own bytes take a grid row index and an 8-pixel column index,
 * build the 0x8 by 0x78 rect x = 0x240 + row * 0x40 + (column + 1) * 8,
 * y = 0x160 at +0x10 of its frame, hand that rect to SetDrawMove with the
 * primitive published in g_PrimCursor and then call appendRenderPrim(6, 0x18);
 * both argument roles stay described by that arithmetic because the emitter was
 * unlifted when this span was written.
 * @source 0x801F41F0
 */
extern void renderSetDrawOrigin(s16 row, u8 column);

/* Per-row draw routine at 0x801F4258, still on its asm row. Its own bytes index
 * the byte tables at 0x801F4E78, 0x801F4E7C, 0x801F4E80 and 0x801F4E84 with the
 * grid row its first argument carries, then submit that row's primitives
 * through RotTransPers, SetDrawMode and SetSemiTrans, so the argument stays a
 * row index by construction and nothing else is claimed about the body.
 * @source 0x801F4258
 */
extern void renderGridRowPrimitives(s16 row);

/* @source 0x801F3EE4
 * @behavior Overlay step handler: entry 2 of the six-handler run based at
 *           0x801F4E54 that this target's byte-+0x02 dispatcher at 0x801F3D60
 *           selects, so no jal reaches this body. It reads the scratchpad
 *           work-record pointer cell 0x1F800044 and halves the record byte
 *           +0x09 to index the draw-move column table at 0x801F4E6C, handing
 *           that step byte together with the record's signed halfword +0x36 to
 *           the draw-move emitter at 0x801F41F0, which submits one 8 by 0x78
 *           move block. A second cell read advances byte +0x09 by one, and a
 *           third cell read gates the advanced byte: once it has reached 5 the
 *           function clears byte +0x09 and, through a fourth cell read,
 *           advances the record's dispatch state byte +0x02 by one, which
 *           selects entry 3 of the same run for the next frame. A fifth cell
 *           read then passes the record's halfword +0x36 to the per-row draw
 *           routine at 0x801F4258. The 0x18-byte frame holds the return address
 *           at +0x10; the function takes no arguments and returns nothing.
 *
 * Name evidence: the handler table at 0x801F4E54 holds this span's address as
 *   its word 2, between the entry-1 handler 0x801F3E38 and the entry-3 handler
 *   0x801F3F98, and dispatcher 0x801F3D60 indexes that table with work byte
 *   +0x02, so this body draws one move block of the run and advances that
 *   dispatch state to the next entry. It is the two-frames-per-step member of
 *   the run: its halved step indexes the table at 0x801F4E6C exactly as the
 *   sibling at 0x801F4148 halves the step for its table at 0x801F4E74, while
 *   the sibling at 0x801F40B4 divides by three for its table at 0x801F4E70.
 *   The trailing per-row call is the one 0x801F4148 makes, and the
 *   state-advance pair (clear byte +0x09, then increment the dispatch state
 *   byte +0x02) is the join block the entry-1 and entry-3 handlers at 0x801F3E38
 *   and 0x801F3F98 carry. Roles this span does not establish stay structural:
 *   the emitter's two arguments, the row routine's single argument and the
 *   three column tables are described by their arithmetic only.
 *
 * Shape evidence: the statement order, the pointer-local spelling for the
 *   scratchpad cell and the reload grouping come from the exact siblings at
 *   0x801F40B4 and 0x801F4148 of this payload. Every literal here is this
 *   span's own: the halving shift, the table base 0x801F4E6C, the bound 5 and
 *   the increment of the dispatch state byte. The dispatch-state increment is
 *   the one place this span differs from the sibling at 0x801F4148, whose
 *   bytes store the constant 3 in the branch delay slot instead of loading,
 *   incrementing and storing byte +0x02.
 *
 * Clone was declined on measured evidence: the sibling comment on the
 *   near-identical handler at 0x801F4148 records that a scan of every payload
 *   under out/binaries for this body's address-free prefix found only this
 *   payload at 0x801F3EE4 and 0x801F4148, which differ at the table base
 *   0x4E6C/0x4E74, the bound 5/7 and this increment against the stored
 *   constant 3, so no byte-identical twin exists. The data lever was declined
 *   by this target's empty data-candidate list and the carve lever by a span
 *   that opens on its own entry and ends at the next declared boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderMoveBlockAdvance(
    void) {
  u8* drawWork;
  u8* incWork;
  u8* gateWork;
  u8* nextStepWork;
  u8* rowWork;
  u8 step;

  drawWork = workRecordCursor1F800044;
  step = (u8)((u32)drawWork[0x09] / 2);
  renderSetDrawOrigin(FIELD_REF(s16, drawWork, 0x36),
                moveBlockAdvanceColumn[step]);
  incWork = workRecordCursor1F800044;
  incWork[0x09]++;
  gateWork = workRecordCursor1F800044;
  if (gateWork[0x09] >= 5u) {
    gateWork[0x09] = 0;
    nextStepWork = workRecordCursor1F800044;
    nextStepWork[0x02] += 1;
  }
  rowWork = workRecordCursor1F800044;
  renderGridRowPrimitives(FIELD_REF(s16, rowWork, 0x36));
}
