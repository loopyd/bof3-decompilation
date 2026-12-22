#include "bof3/ui/game00_internal.h"

extern void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */
extern void dispatchFrontFrame(void); /* @source 0x80199368 @kind function */

/* @source 0x80198C38
 * @behavior Waits for the shared effect-busy gate to clear, yielding callback
 * slots and dispatching front frames between checks.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drainEffectBusy(u8 arg0) {
  u8 force_update;

  force_update = arg0;
  while (1) {
    yieldCallbackSlotScheduler(1);
    if (effectBusy == 0 && force_update == 0) {
      yieldCallbackSlotScheduler(1);
      break;
    }
    dispatchFrontFrame();
    if (effectBusy == 0) {
      break;
    }
  }
}
