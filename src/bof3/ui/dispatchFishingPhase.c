#include "bof3/ui/game00_internal.h"

/* @behavior dispatches the current front-end fishing phase through the fishing
 * phase table fishingPhaseTable at 0x801C7B88, indexed by the u16 sub-state
 * word at 0x80143B92.
 * @source 0x801984AC
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchFishingPhase(void) {
  fishingPhaseTable[frontPhaseIndexState]();
}
