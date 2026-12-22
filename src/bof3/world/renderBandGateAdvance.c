#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared overlay state word. This handler compares the whole word against a
 * packed pair of halfwords; other scenes write small values through the
 * leading halfword, so the word load belongs to this target's own use.
 * @source 0x80143B90 @kind data
 */
extern u32 frontMainState;

/* Status halfword whose 0x4000 bit arms the step advance below, at this
 * target's own address.
 * @source 0x801EB6B2 @kind data
 */
extern u16 enemyStatusFlagTable;

/* Block drawer at 0x801F4E70, still unlifted assembly inside this target, so
 * only its prototype is declared. It draws the four-way block set that the
 * ramp and step handlers of this overlay select with a variant index. */
void submitIndexedBlockCopy(u32 variant);

/* Drawing pass at 0x801F49A0, still unlifted assembly inside this target; the
 * sibling step handlers run it with pass 1 after advancing the band counter. */
void renderIndexedQuadPass(u32 pass);

/* @source 0x801F4108
 * @behavior Overlay step handler, entry 7 of the work-byte-2 handler table at
 *           0x801F5954. While the shared overlay state word at 0x80143B90
 *           holds 0x00050005 and the status halfword at 0x801EB6B2 has its
 *           0x4000 bit set, it advances the work record's byte 0x02 through a
 *           fresh read of the scratchpad pointer cell 0x1F800044, so the next
 *           frame dispatches entry 8 of the same table. It then rewinds the
 *           record's byte 0x09 to zero when that byte stands at 0x0F and, on
 *           every tick whose byte 0x09 is a multiple of five, hands the block
 *           drawer submitIndexedBlockCopy the band index (byte 0x09 / 5) + 7.
 *           It then reloads the cell, advances byte 0x09 by one and runs the
 *           drawing pass renderIndexedQuadPass(1). Takes no arguments, returns nothing
 *           and uses a 0x18-byte frame that holds only the saved return
 *           address at 0x10. The roles of the state word, the status halfword
 *           and the callees beyond those uses stay described by address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBandGateAdvance(
    void) {
  u8* work;
  u8* bandCursor;
  u8* tickCursor;
  u8* stepCursor;
  u32 ticks;

  if (frontMainState == 0x00050005u && (enemyStatusFlagTable & 0x4000) != 0) {
    work = scratchpadWorkPointer;
    work[2]++;
  }
  bandCursor = scratchpadWorkPointer;
  if (bandCursor[9] == 0x0F) {
    bandCursor[9] = 0;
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
