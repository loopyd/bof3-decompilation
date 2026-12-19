#include "bof3/world/area02414_internal.h"

/* @behavior entry-3 handler of the overlay entry table (workStepHandlers):
 * clears selectedWorkRecordTable and increments scratch-work byte 0x01.
 * @source 0x801F2DB4
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetAndAdvanceScratch(void) {
  u8* work;

  work = (u8*)WORLD00_AREA024_SCRATCH_PTR;
  selectedWorkRecordTable = 0;
  work[1]++;
}
