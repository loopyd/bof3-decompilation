#include "bof3/ui/commu00_internal.h"

/* @source 0x801F17A4
 * @behavior Once the EMI loader reports the streamed slot ready, calls the
 * shared 0x8014E284 routine, publishes 1 into paletteStageSerial, clears the four bytes
 * at overlayStepGroupState and the two bytes at selectionGatePairState, and advances the fairy
 * progress byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void commitStreamedSlotState(void) {
  if (func_80162D00() == 0) {
    return;
  }
  func_8014E284();
  paletteStageSerial = 1;
  overlayStepGroupState[0] = 0;
  overlayStepGroupState[1] = 0;
  overlayStepGroupState[2] = 0;
  overlayStepGroupState[3] = 0;
  selectionGatePairState[0] = 0;
  selectionGatePairState[1] = 0;
  fairyProgress[0] += 1;
}
