#include "bof3/ui/game00_internal.h"

/* @behavior dispatches the current front-end status phase through the status
 * phase table statusPhaseTable at 0x801C7B44, indexed by the u16 sub-state
 * word at 0x80143B92.
 * @source 0x801975E4
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchStatusPhase(void) {
  statusPhaseTable[frontPhaseIndexState]();
}
