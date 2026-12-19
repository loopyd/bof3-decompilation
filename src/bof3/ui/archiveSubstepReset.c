#include "bof3/ui/shop00_internal.h"

/* @source 0x801D472C
 * @behavior sub-step handler of the phase table valuePanelSubstepTable: clears the
 *           overlay-local byte panelConfirmGateState and arms panelVariantState with 0x17, emits
 *           the shop panel strip through renderPanelStrip with the fixed panel
 *           arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM CLUT-bank byte
 *           clutBank as the fifth argument, clears panelCancelFlagState, archives the
 *           sub-step byte D_80148652 incremented by one into archivedSubstepState, then
 *           sets D_80148652 to 0x13 and re-arms phaseTimer with 2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void archiveSubstepReset(void) {
  u8* step = &D_80148652;
  u8 previous;

  panelConfirmGateState = 0;
  panelVariantState = 0x17;
  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  panelCancelFlagState = 0;
  previous = *step;
  *step = 0x13;
  phaseTimer = 2;
  archivedSubstepState = previous + 1;
}
