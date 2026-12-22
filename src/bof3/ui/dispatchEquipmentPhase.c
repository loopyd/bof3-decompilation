#include "bof3/ui/game00_internal.h"

/* @behavior dispatches the current front-end sub-state through the equipment
 * phase table equipmentPhaseTable at 0x801C7B98, indexed by the u16 sub-state
 * word at 0x80143B92.
 * @source 0x80198744
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEquipmentPhase(void) {
  equipmentPhaseTable[frontPhaseIndexState]();
}
