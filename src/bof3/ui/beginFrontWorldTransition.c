#include "bof3/ui/game00_internal.h"

extern void dispatchWorkRecordHandler(void); /* @source 0x80167344 @kind function */
extern void runWorldTransitionServices(void); /* @source 0x80199308 @kind function */

/* @source 0x80198B00
 * @behavior Calls dispatchWorkRecordHandler followed by runWorldTransitionServices, then stores 2 in
 * frontMainState only while D_80143BB0 reads 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void beginFrontWorldTransition(void) {
  dispatchWorkRecordHandler();
  runWorldTransitionServices();
  if (D_80143BB0 == 0) {
    frontMainState = 2;
  }
}
