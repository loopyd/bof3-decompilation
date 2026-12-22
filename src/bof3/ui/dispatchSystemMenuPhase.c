#include "bof3/ui/game00_internal.h"

/* @behavior dispatches the current front-end sub-state through the system-menu
 * phase table systemMenuPhaseTable at 0x801C7BA4, indexed by the u16 sub-state
 * word at 0x80143B92.
 * @source 0x80198904
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSystemMenuPhase(void) {
  systemMenuPhaseTable[frontPhaseIndexState]();
}
