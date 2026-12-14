#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

void renderShadedSteppingDepth(
    s32 arg0, s32 arg1);
void renderRadialCellsArgument(
    s32 arg0);

/* @source 0x801F4F44
 * @behavior Overlay step handler, entry 0 of the work-byte-2 handler table at
 *           0x801F5A28. It re-reads the work-record pointer cell at scratchpad
 *           0x1F800044 for each access group: hands the record's byte at 0x09
 *           to the drawer
 *           renderShadedSteppingDepth
 *           together with 0x80, hands that same byte to the drawer
 *           renderRadialCellsArgument,
 *           increments byte 0x09 through a
 *           fresh cell read, then re-reads the cell once more and advances the
 *           byte-2 dispatch step when byte 0x09 has reached 8. Both callees
 *           emit display-list primitives (SetPolyFT4 with RotTransPers4, and
 *           SetDrawMode with RotTransPers), so byte 0x09 is a drawing step
 *           counter. Takes no arguments, returns nothing and uses a 0x18-byte
 *           frame for the saved return address.
 * @status exact
 * @match 100.00
 * @residual none
 * Two pointer locals, not one: the original keeps the two drawing groups in
 * $v0 and the two step groups in $v1, and one variable reused across all four
 * groups becomes a single pseudo that takes $v1 throughout.
 */
void renderWorkStepAdvance(void) {
  u8* drawCell;
  u8* stepCell;

  drawCell = scratchpadWorkPointer;
  renderShadedSteppingDepth(
      drawCell[9], 0x80);
  drawCell = scratchpadWorkPointer;
  renderRadialCellsArgument(
      drawCell[9]);
  stepCell = scratchpadWorkPointer;
  stepCell[9]++;
  stepCell = scratchpadWorkPointer;
  if (stepCell[9] >= 8) {
    stepCell[2]++;
  }
}
