#include "bof3/world/area03004_internal.h"

/* @behavior Attempts to consume one unit of the entry ID in byte 0x80145026
 * through setSlotGroupValue(3, entry ID, 1, 0). A zero low-byte result
 * clears bytes 0x80145026 and 0x80145027. Always runs
 * confirmSelectionStep afterward.
 * @source 0x801DC4B8
 * @status exact
 * @match 100.00
 * @residual none
 */
void consumeUnitPairedConfirm(void) {
  u8* entryId = &lowerEquipmentIndexState;

  if (setSlotGroupValue(3, *entryId, 1, 0) == 0) {
    *entryId = 0;
    equipmentChangedState = 0;
  }
  confirmSelectionStep();
}
