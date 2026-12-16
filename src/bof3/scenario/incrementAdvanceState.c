#include "bof3/bof3.h"
#include "bof3/core/slus_variables.h"

extern u8* workObjectPointer; /* @source 0x1F800044 @kind unknown */
void renderRadialRingEffect(u8 value);
void spawnFlashRecords(void);
s32 stateTableReportActive(void);

/* @source 0x801F7480
 * @behavior Calls renderRadialRingEffect with unsigned work byte 9, calls
 * spawnFlashRecords only when bit 0 of the shared word at 0x80143E6C is clear,
 * then calls stateTableReportActive and discards its result. Adds four to work byte 9
 * modulo 256 and tests the reloaded byte. On zero, reloads byte 9 with 32
 * and increments state byte 1. Reloads the scratchpad work pointer after
 * calls and stores, preserving possible aliases with its cell at 0x1F800044.
 * Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void incrementAdvanceState(void) {
  renderRadialRingEffect(workObjectPointer[9]);
  if ((D_80143E6C & 1) == 0) {
    spawnFlashRecords();
  }
  stateTableReportActive();
  workObjectPointer[9] += 4;
  if (workObjectPointer[9] == 0) {
    workObjectPointer[9] = 32;
    workObjectPointer[1]++;
  }
}
