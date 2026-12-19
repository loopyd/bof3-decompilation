#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801D9E40
 * @behavior Dispatches shared pad-state mask GAME_FRONT_PAD_STATE & 0xD4. The 0x04 and
 * 0x80 arms select work modes 0x0A and 9; the 0x10 arm advances work
 * step 3. The 0x40 arm selects mode 9 when either shared byte
 * lowerEquipmentIndexState or upperEquipmentIndexState is zero. Otherwise it tests the
 * matching-slot count: a passing test with retreatPanelXTo132 zero sets that
 * byte to 1 and selects work step 7. A failed test clears retreatPanelXTo132.
 * The other count-test paths select work mode 2 and clear work step 3.
 * @status exact
 * @match 100.00
 * @residual none
 */
/* Five arm bodies read the scratchpad cursor cell through
 * WORLD00_AREA030_SCRATCH_PTR, the constant-address volatile form the exact
 * sibling confirmSelectionStep (0x801DDDBC) already uses, while the 0x10 arm and
 * every second `work[3]` read keep the scratchpadWorkPointer symbol view. Both spellings
 * name the same volatile cell (WEAK_SYMBOL_AT(scratchpadWorkPointer, 0x1F800044)). The
 * constant-address arms make the `selectionMode = 7` / `retreatPanelXTo132 = 1` constant the
 * head of its block, so reorg fills the preceding branch delay slot
 * (`beq ...,0x04` / `beq ...,0x80` / `bnez retreatPanelXTo132`), which is where the
 * retained symbol-only spelling lost three instructions (+12 bytes). */
void selectPadMatchingLatch(void) {
  u8 *work;

  switch (GAME_FRONT_PAD_STATE & 0xD4) {
  case 0x10:
    selectionMode = 7;
    frontendStepState = 4;
    work = scratchpadWorkPointer;
    work[3]++;
    break;
  case 0x80:
    selectionMode = 7;
    frontendStepState = 4;
    work = WORLD00_AREA030_SCRATCH_PTR;
    work[2] = 9;
    scratchpadWorkPointer[3] = 0;
    break;
  case 0x40:
    selectionMode = 7;
    if (lowerEquipmentIndexState == 0 || upperEquipmentIndexState == 0) {
      work = WORLD00_AREA030_SCRATCH_PTR;
      frontendStepState = 4;
      work[2] = 9;
      scratchpadWorkPointer[3] = 0;
    } else {
      if ((u8)checkMatchingSlotCount() != 0) {
        if (retreatPanelXTo132 == 0) {
          retreatPanelXTo132 = 1;
          work = WORLD00_AREA030_SCRATCH_PTR;
          frontendStepState = 4;
          work[3] = 7;
          break;
        }
      } else {
        retreatPanelXTo132 = 0;
      }
      work = WORLD00_AREA030_SCRATCH_PTR;
      work[2] = 2;
      scratchpadWorkPointer[3] = 0;
    }
    break;
  case 0x04:
    selectionMode = 7;
    frontendStepState = 4;
    work = WORLD00_AREA030_SCRATCH_PTR;
    work[2] = 0xA;
    scratchpadWorkPointer[3] = 0;
    break;
  }
}
