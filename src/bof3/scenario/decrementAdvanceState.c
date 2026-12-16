#include "bof3/bof3.h"
#include "bof3/core/slus_variables.h"

extern u8* workObjectPointer; /* @source 0x1F800044 @kind unknown */
void renderRadialRingEffect(u8 value);
void spawnFlashRecords(void);
s32 stateTableReportActive(void);

/* @source 0x801F752C
 * @behavior Entry 2 of the work-byte-1 handler table at 0x801FE26C.
 * Calls renderRadialRingEffect with 255, calls spawnFlashRecords only when bit 0 of
 * the shared word at 0x80143E6C is clear, then calls stateTableReportActive and
 * discards its result. Decrements work byte 9 modulo 256 and tests the
 * stored value. On zero, reloads byte 9 with 252 and increments byte 1.
 * Reloads the scratchpad work pointer after each store on that path,
 * preserving possible aliases with its pointer cell at 0x1F800044.
 * Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementAdvanceState(void) {
  renderRadialRingEffect(255);
  if ((D_80143E6C & 1) == 0) {
    spawnFlashRecords();
  }
  stateTableReportActive();
  if (--workObjectPointer[9] == 0) {
    workObjectPointer[9] = 252;
    workObjectPointer[1]++;
  }
}
