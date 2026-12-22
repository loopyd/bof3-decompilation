#include "bof3/bof3.h"

extern u8 frontSideRouteState;
extern u8 D_80146866;
extern u16* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* @source 0x801F43B8
 * @behavior Overlay handler: advances the halfword at offset 0x0A of the work
 *           record published through the global pointer cell 0x80148210 by 3
 *           when the front-side byte frontSideRouteState reads 2 while the shared mode
 *           byte D_80146866 is clear, and again when frontSideRouteState reads 1. The
 *           front-side byte is re-read for the second test, and both blocks use
 *           the same three instructions on the published halfword. Takes no
 *           arguments, returns nothing and uses no stack frame.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceFrontCondition(void) {
  if (frontSideRouteState == 2 && D_80146866 == 0) {
    workCounterRecordState[5] += 3;
  }

  if (frontSideRouteState == 1) {
    workCounterRecordState[5] += 3;
  }
}
