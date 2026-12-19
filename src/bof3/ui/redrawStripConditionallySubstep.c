#include "bof3/ui/shop00_internal.h"

/* @source 0x801D456C
 * @behavior shop UI sub-step handler at entry 5 of the sub-step table
 *           submitEffectUnlessUnset, which the dispatcher dispatchUiPhaseTable1 selects with the UI
 *           sub-step byte D_80148652: emits the shop panel strip through
 *           renderPanelStrip with the fixed panel arguments (0x14, 0x12, 0x118,
 *           0x13) and the main-RAM CLUT-bank byte clutBank as the fifth
 *           argument. When the saved-state byte D_8014865C holds the -1
 *           sentinel it submits the texture row 0x1C at row 0x16 through
 *           drawEncodedTextAt with the value returned by resolveTextHandle(0x1D) and
 *           takes the advance decision from the low byte of renderOptionPromptChoice;
 *           otherwise the decision is bit 2 of the global gate halfword
 *           D_801490A4. A nonzero decision advances the UI sub-step byte
 *           D_80148652 by one.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The gate arm is written first, so the sentinel arm is the one the original
 * places out of line behind a forward jump. The resolveTextHandle result goes
 * through a local because the original stores it into the outgoing argument
 * slot directly after that call, before the drawEncodedTextAt argument setup;
 * passing it in place, as the sibling appendDimRedrawStrip does,
 * puts the store in the later `jal` delay slot instead.
 */
void redrawStripConditionallySubstep(void) {
  u32 prim;
  u32 advance;

  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  if (D_8014865C != -1) {
    advance = D_801490A4 & 0x2;
  } else {
    prim = resolveTextHandle(0x1D);
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, prim);
    advance = renderOptionPromptChoice() & 0xFF;
  }
  if (advance != 0) {
    D_80148652 += 1;
  }
}
