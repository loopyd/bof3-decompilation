#include "bof3/battle/battle03_internal.h"

/* @source 0x801DF768
 * @behavior Index 0 of the local byte-2 handler table localSelectionHandlers dispatched by
 * driveLocalSelectState. While the battle selection gate byte 0x801462EF is set and the
 * active selection slot byte activeSelectionSlotState either equals scratch work byte +0x05 or
 * carries bit 0x80, submits the scratch work record's own positional effect
 * through submitPositionEffect (zero offsets, mode 0), stores the returned effect byte
 * at scratch work byte +0x07 (the array index the next handler func_801DF7EC
 * expands into the 12-byte D_80145BD4 records) and advances the scratch state
 * byte +0x02 to 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitScratchPositionEffect(void) {
  if (battleSelectionGate != 0) {
    if (*activeSelectionSlotState == battleWork[5] || (*activeSelectionSlotState & 0x80) != 0) {
      battleWork[7] = submitPositionEffect((void*)battleWork, 0, 0, 0, 0);
      battleWork[2] = 1;
    }
  }
}
