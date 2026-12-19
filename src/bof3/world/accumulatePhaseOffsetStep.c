#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell this overlay publishes and every handler
 * of the target reads. The original materialises the cell with `lui` plus an
 * offset load for each read, so the body names the cell where a read sits
 * outside the first statement and keeps one pointer local for the update pair
 * that shares a base. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* Shared main-RAM flag bank whose bit the rollover clears. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Shared bit service of the main executable that clears one bit of a flag
 * bank: the original passes the bank address and the record halfword 0x34
 * unchanged. */
extern void clearSharedFlagBit(void* flag_bank, u16 bit_index); /* @source 0x8015B5A8 */

/* Per-phase offset deltas of this payload: one byte per work record halfword
 * 0x3A, read as an unsigned byte and applied as a signed byte. The four bytes
 * at 0x801F3670 are 0x04, 0x04, 0xFC and 0xFC, so the depth steps by 4, 4, -4
 * and -4. */
extern u8 D_801F3670[]; /* @source 0x801F3670 @kind data */

extern void stampBandCellGrids(void); /* @source 0x801F2DE8 */
extern void renderBandQuadRun(void);  /* @source 0x801F3070 */

/* @source 0x801F2D28
 * @behavior Overlay step handler of the work record published at the
 *           scratchpad pointer cell 0x1F800044: it is entry 2 of this payload's
 *           handler run at 0x801F3658, which the target's exact dispatcher
 *           callWorkStepTable indexes with the record state byte at +0x02. One
 *           call takes the unsigned byte that the record halfword 0x3A selects
 *           from the payload table 0x801F3670, advances the byte step counter
 *           at +0x09 by one, and adds that byte as a signed value to the record
 *           halfword 0x3E. Once the counter has reached 0x10 it advances the
 *           halfword 0x3A by one modulo four, clears the flag bit that the
 *           record halfword 0x34 names in the shared flag bank 0x80144F28
 *           through the shared clear service 0x8015B5A8, and steps the dispatch
 *           state byte at +0x02 back down by one, which returns the next
 *           dispatch to the previous handler. Both the rolled-over and the
 *           plain path finish by repainting the band through the payload table
 *           pass stampBandCellGrids and the quad run renderer renderBandQuadRun,
 *           whose results are discarded.
 *
 *           Reading and shape: the record is read through the scratchpad cell
 *           three times. The first load feeds the counter and depth update, the
 *           second is taken after the counter store and feeds the rollover test
 *           and the body up to the clear call, and the third is taken after that
 *           call for the state step; the clear call is the only call the record
 *           survives, so the body reads 0x3A and 0x34 through the second
 *           pointer. The rollover test compares the incremented counter with
 *           0x10 as an unsigned byte, the table byte is read before the counter
 *           store and its sign extension is applied where the depth adds it,
 *           and the handler takes no arguments, returns nothing and keeps only
 *           $ra in its 0x18-byte frame. The table byte is loaded as an unsigned
 *           byte and converted at the addition, and the cell load precedes the
 *           frame creation.
 *
 *           Boundary and levers: the payload span 0x801F2D28-0x801F2DE7 is one
 *           complete function of 0xC0 bytes that opens on a pointer-cell load
 *           ahead of its frame and closes on its own jr $ra, and the third word
 *           of the handler run 0x801F3658 names it, so it is neither data nor a
 *           fragment and the data and carve levers do not apply. No other
 *           payload holds this body's three table and cell references, so no
 *           clone dry-run was owed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void accumulatePhaseOffsetStep(void) {
  u8* work;
  u8* next;
  u8 delta;

  work = D_1F800044;
  delta = D_801F3670[*(s16*)(work + 0x3A)];
  work[9] = work[9] + 1;
  next = D_1F800044;
  *(u16*)(work + 0x3E) = *(u16*)(work + 0x3E) + (s8)delta;
  if (next[9] >= 0x10u) {
    *(u16*)(D_1F800044 + 0x3A) = (*(u16*)(D_1F800044 + 0x3A) + 1) & 3;
    clearSharedFlagBit(&exeFlagBank, *(u16*)(D_1F800044 + 0x34));
    D_1F800044[2] = D_1F800044[2] - 1;
  }
  stampBandCellGrids();
  renderBandQuadRun();
}
