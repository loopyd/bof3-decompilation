#include "bof3/ui/game00_internal.h"

extern void runWorldTransitionServices(void); /* @source 0x80199308 @kind function */

/* @source 0x80198B6C
 * @behavior Calls stepWorldPositionTarget followed by runWorldTransitionServices, then
 * clears frontPhaseIndexState when D_801492D8 equals -682 and D_801492DC equals 512.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceFrontWorldTarget(void) {
  stepWorldPositionTarget();
  runWorldTransitionServices();
  if (D_801492D8 == -682 && D_801492DC == 512) {
    frontPhaseIndexState = 0;
  }
}
