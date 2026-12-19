#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D0C88
 * @behavior decrements the shared step byte at 0x801D4289, draws every one of
 *           the D_80146254 0x140-byte-stride records at 0x80145FCC through
 *           renderMasterListRow and renderMasterSummaryPanel, emits the shared panel strip
 *           through renderPanelStrip, then clears the 0x801D428A step byte and
 *           advances the handler index once the step byte reaches 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementPanelSlideIndex(void) {
  s32 i;

  panelSlidePhaseState = panelSlidePhaseState - 1;

  for (i = 0; i < D_80146254; i++) {
    renderMasterListRow(0x11 - panelSlidePhaseState * 36, 0x3E + i * 0x36,
                  characterIndexTable[i * 0x140], i);
    renderMasterSummaryPanel(panelSlidePhaseState * 40 + 0x89, 0x3E + i * 0x36,
                  characterIndexTable[i * 0x140]);
  }

  renderPanelStrip(0x14, (0x10 - panelSlidePhaseState * 10) & 0xFFFE, 0x118, 0x13,
                clutBank);

  if (panelSlidePhaseState == 0) {
    entryCursorStepState = 0;
    handlerIndexState = handlerIndexState + 1;
  }
}
