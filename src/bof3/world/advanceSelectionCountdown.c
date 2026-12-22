#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell; the original re-reads it with its own
 * `lui`/`lw` pair before each of the four record accesses. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */
/* Shared countdown halfword that the scenario code steps. */
extern u16 frontStepCountdownState; /* @source 0x80146876 @kind data */
/* Shared record pointer whose +0x0A halfword is the active step's countdown. */
extern u16* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* @source 0x801F2E60
 * @behavior Overlay handler and entry 1 of both two-word work-byte-0x04 handler
 *           tables of this payload, the step table at 0x801F40F0 and the
 *           sequence table at 0x801F40FC. Reads work byte 0x0A through the
 *           scratchpad pointer cell 0x1F800044 into a local, stores that value
 *           plus 0xFF back into work byte 0x0A (the original spells the
 *           countdown step as an addition of 0xFF rather than a subtraction,
 *           and the store sits in the delay slot of the test, so it runs on
 *           both paths), and when the previously read value was 0 also reloads
 *           the pointer cell and clears work byte 0x04 so the next frame
 *           dispatches to entry 0 of the active table. Then reads the shared
 *           countdown halfword 0x80146876: when it reads 0 the body reloads
 *           the pointer cell twice and clears work byte 0x04 and work byte 0x0A
 *           to 0, and when it is nonzero the body reloads the shared record
 *           pointer 0x80148210 and subtracts 2 from its +0x0A halfword. Takes
 *           no arguments, calls nothing and returns nothing; the function is a
 *           frameless leaf with no saved registers.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceSelectionCountdown(void) {
  u8 count;

  count = D_1F800044[0xA];
  D_1F800044[0xA] = count + 0xFF;
  if (count == 0) {
    D_1F800044[4] = 0;
  }
  if (frontStepCountdownState == 0) {
    D_1F800044[4] = 0;
    D_1F800044[0xA] = 0;
  } else {
    workCounterRecordState[5] -= 2;
  }
}
