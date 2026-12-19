#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */

void rebuildTrailHeadings(u8* buffer);
void renderTrailFan(u8* buffer);
void queueFrontendCue(u32 cue);

/* @source 0x801F71C0
 * @behavior Entry 2 of the eight-word overlay handler run based at 0x801FDD50.
 * It runs the trail rebuild at 0x801F88B8 and then the trail draw pass at
 * 0x801F8BE8 on the trail buffer base 0x800E48E0. It then loads the scratchpad
 * work pointer and decrements the work object's byte at offset 0x09, storing it
 * unconditionally; when the decremented byte is zero it calls the shared cue
 * dispatcher at 0x8015DF18 with cue 0x203, re-reads the pointer cell, stores
 * 0x20 into the work object's byte at 0x09 and, through a third read of the
 * cell, increments its byte at 0x02 to advance the handler run. Takes no
 * arguments, returns nothing, and its 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceTimedPairCue(void) {
  u8* work;
  u8* next;
  u8 count;

  rebuildTrailHeadings(PSX_PTR(u8, 0x800E48E0u));
  renderTrailFan(PSX_PTR(u8, 0x800E48E0u));
  work = workPointerCell;
  count = (u8)(work[9] - 1);
  work[9] = count;
  if (count == 0) {
    queueFrontendCue(0x203);
    next = workPointerCell;
    next[9] = 0x20;
    workPointerCell[2]++;
  }
}
