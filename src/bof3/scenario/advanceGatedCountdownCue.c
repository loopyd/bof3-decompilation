#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */

void rebuildTrailHeadings(u8* buffer);
void renderTrailFan(u8* buffer);
void func_80196070(void);
void queueFrontendCue(u32 cue);

/* @source 0x801F7FA4
 * @behavior Entry 5 of the twelve-word handler run at 0x801FDDC0 and word 3 of
 * the ten-word run at 0x801FDDC8. It runs the trail rebuild at 0x801F88B8 and
 * the trail draw pass at 0x801F8BE8 on the trail buffer base 0x800E48E0. It
 * then loads the scratchpad work pointer, decrements the work object's byte at
 * offset 0x09 and, when that decremented byte is zero, reads the work object's
 * byte at offset 0x06: a zero byte calls the shared work-area reset helper at
 * 0x80196070, while a non-zero byte calls the shared cue dispatcher at
 * 0x8015DF18 with cue 0x204, re-reads the pointer cell to store 0x20 in the
 * byte at 0x09, and through a third read of the cell increments the byte at
 * 0x02. Takes no arguments, returns nothing, and its 0x18-byte frame keeps only
 * $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceGatedCountdownCue(void) {
  u8* work;
  u8 count;

  rebuildTrailHeadings(PSX_PTR(u8, 0x800E48E0u));
  renderTrailFan(PSX_PTR(u8, 0x800E48E0u));
  work = workPointerCell;
  count = (u8)(work[9] - 1);
  work[9] = count;
  if (count == 0) {
    if (workPointerCell[6] == 0) {
      func_80196070();
    } else {
      queueFrontendCue(0x204);
      workPointerCell[9] = 0x20;
      workPointerCell[2]++;
    }
  }
}
