#include "bof3/ui/game00_internal.h"

/* @behavior dispatches the current front-end sub-state through the front route
 * workflow table frontRouteWorkflowTable at 0x801C7B54, indexed by the u16
 * sub-state word at 0x80143B92.
 * @source 0x80197A24
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchFrontRouteWorkflow(void) {
  frontRouteWorkflowTable[frontPhaseIndexState]();
}
