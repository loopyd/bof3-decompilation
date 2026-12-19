#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Block drawer at 0x801F4E70, still unlifted assembly inside this target, so
 * only its prototype is declared. It draws the four-way block set that the
 * ramp and step handlers of this overlay select with a variant index. */
void submitIndexedBlockCopy(u32 variant);

/* @source 0x801F44B0
 * @behavior Overlay step handler, entry 12 of the work-byte-2 handler table at
 *           0x801F5954. It reads the work record published at the scratchpad
 *           pointer cell 0x1F800044 and treats that record's byte 0x09 as a
 *           five-tick band counter: while the byte's remainder modulo five is
 *           zero it hands the block drawer submitIndexedBlockCopy the band
 *           index (byte 0x09 / 5) + 4. It then re-reads the cell and advances
 *           byte 0x09 by one. A further cell read tests the advanced byte's
 *           band again: once it has reached band 3 (byte 0x09 = 0x0F through
 *           0x13) the handler increments the record's work byte 0x02 so the
 *           next frame dispatches entry 13 of the same table and, through one
 *           more cell read, restarts byte 0x09 at 1. Takes no arguments,
 *           returns nothing and uses a 0x18-byte frame that keeps the return
 *           address at 0x14 and, at 0x10, the register that holds the divisor
 *           constant across the second division. The role of the callee beyond
 *           its drawing effect stays described by address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBandCycleReset(
    void) {
  u8* work;
  u8* tickCursor;
  u8* bandCursor;
  u8* stepCursor;
  u32 ticks;
  u32 bandTicks;

  work = scratchpadWorkPointer;
  ticks = work[9];
  if ((u8)(ticks % 5) == 0) {
    submitIndexedBlockCopy((u8)(ticks / 5) + 4);
  }
  tickCursor = scratchpadWorkPointer;
  tickCursor[9]++;
  bandCursor = scratchpadWorkPointer;
  bandTicks = bandCursor[9];
  if ((u8)(bandTicks / 5) == 3) {
    bandCursor[2]++;
    stepCursor = scratchpadWorkPointer;
    stepCursor[9] = 1;
  }
}
