#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared per-frame counter, incremented once for each displayed frame. */
extern u32 D_80143E6C;

/* Scenario progress byte of the shared main executable. */
extern u8 g_ScenarioProgress;

void submitIndexedBlockCopy(u32 variant);
void renderIndexedQuadPass(u32 pass);
void renderSplitBlockBackdrop(void);

/* @source 0x801F3D68
 * @behavior Overlay step handler, entry 2 of the work-byte-2 handler table at
 *           0x801F5954. It reads the work record published at the scratchpad
 *           pointer cell 0x1F800044 and raises the signed halfword at 0x32 by
 *           one while it stays below 0x80; once that halfword has reached
 *           0x80 it increments work byte 0x02 so the next frame dispatches
 *           entry 3 and writes 0x0D to the shared scenario progress byte at
 *           0x80146864. It then reads the shared frame counter at 0x80143E6C
 *           and, when the counter is a multiple of five, calls the block
 *           drawer submitIndexedBlockCopy with the four-way variant
 *           (counter / 5) & 3. Every frame ends with renderIndexedQuadPass(0),
 *           renderIndexedQuadPass(1) and the four-block drawer
 *           renderSplitBlockBackdrop, which emits four SetDrawMove blocks
 *           anchored on the record's fixed-point x/y pair at 0x34/0x38. Takes
 *           no arguments, returns nothing and uses a 0x20-byte frame that holds
 *           only the saved return address at 0x18. The roles of the halfword at
 *           0x32 and of the three callees beyond their drawing effects stay
 *           described by offset and address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateArmCountdownRaise(
    void) {
  u8* work;
  s16 arm;
  u32 frame;

  work = scratchpadWorkPointer;
  arm = *(s16*)(work + 0x32);
  if (arm < 0x80) {
    *(s16*)(work + 0x32) = arm + 1;
  } else {
    work[2]++;
    g_ScenarioProgress = 0x0D;
  }
  frame = D_80143E6C;
  if (frame % 5 == 0) {
    submitIndexedBlockCopy((frame / 5) & 3);
  }
  renderIndexedQuadPass(0);
  renderIndexedQuadPass(1);
  renderSplitBlockBackdrop();
}
