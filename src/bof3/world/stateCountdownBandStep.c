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

/* Drawing pass at 0x801F49A0, still unlifted assembly inside this target; the
 * sibling step handlers run it with pass 1 after advancing the band counter. */
void renderIndexedQuadPass(u32 pass);

/* @source 0x801F41EC
 * @behavior Overlay step handler, entry 8 of the work-byte-2 handler table at
 *           0x801F5954: it reads the work record published at the scratchpad
 *           pointer cell 0x1F800044 and rewinds its byte 0x09 to zero when
 *           that byte stands at 0x0F. A second cell read reads the signed
 *           halfword at 0x32 as an arm countdown: while it stays positive the
 *           handler decrements it and leaves the dispatch step alone, and
 *           otherwise it advances the record's byte 0x02 through that same
 *           pointer only while the band index (byte 0x09 / 5 truncated to a
 *           byte) is still zero. It then hands the block drawer
 *           submitIndexedBlockCopy the band index (byte 0x09 / 5) + 7 on every
 *           tick whose byte 0x09 is a multiple of five, advances byte 0x09 by
 *           one through a fresh cell read and runs the drawing pass
 *           renderIndexedQuadPass(1). Takes no arguments, returns nothing and uses a
 *           0x20-byte frame that keeps only the return address at 0x18. The
 *           role of the halfword at 0x32 beyond that countdown and of the two
 *           callees beyond their drawing effects stay described by address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountdownBandStep(
    void) {
  u8* work;
  u8* armCursor;
  u8* tickCursor;
  u8* stepCursor;
  u32 ticks;

  work = scratchpadWorkPointer;
  if (work[9] == 0x0F) {
    work[9] = 0;
  }
  armCursor = scratchpadWorkPointer;
  if (*(s16*)(armCursor + 0x32) > 0) {
    *(s16*)(armCursor + 0x32) -= 1;
  } else if ((u8)(armCursor[9] / 5) == 0) {
    armCursor[2]++;
  }
  tickCursor = scratchpadWorkPointer;
  ticks = tickCursor[9];
  if ((u8)(ticks % 5) == 0) {
    submitIndexedBlockCopy((u8)(ticks / 5) + 7);
  }
  stepCursor = scratchpadWorkPointer;
  stepCursor[9]++;
  renderIndexedQuadPass(1);
}
