#include "bof3/ui/game00_internal.h"

extern void runWorldTransitionServices(void); /* @source 0x80199308 @kind function */

/* @source 0x80198B44
 * @behavior Calls adjustPairedValuesMask followed by runWorldTransitionServices.
 * @status exact
 * @match 100.00
 * @residual none
 */
void adjustWorldPairedValues(void) {
  adjustPairedValuesMask();
  runWorldTransitionServices();
}
