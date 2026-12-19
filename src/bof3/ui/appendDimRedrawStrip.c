#include "bof3/ui/shop00_internal.h"

/* @source 0x801D430C
 * @behavior shop UI sub-step handler at entry 1 of the sub-step table
 *           submitEffectUnlessUnset, which the dispatcher dispatchUiPhaseTable1 selects with the UI
 *           sub-step byte D_80148652: when the global gate halfword frontModeGate
 *           is clear it appends the fullscreen dim tile through
 *           appendFullscreenDimTile and then advances the UI sub-step byte by
 *           one. When the gate is set and the saved-state byte D_8014865C is
 *           not the -1 sentinel, it re-emits the shop panel strip through
 *           renderPanelStrip with the fixed panel arguments (0x14, 0x12, 0x118,
 *           0x13) and the main-RAM CLUT-bank byte clutBank as the fifth
 *           argument, then submits the texture row 0x1C at row 0x16 through
 *           drawEncodedTextAt with the value returned by resolveTextHandle(0xA4).
 *           When the saved-state byte is the -1 sentinel both cells stay
 *           untouched.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The sub-step byte is advanced through a named pointer: the original
 * materializes the byte's address into one register (lui/addiu) and reads and
 * writes it at offset 0, which is the form a pointer local produces
 * (advanceUiSubstep, advancePanelSubstep: same cell, same instruction run). A bare
 * `D_80148652 += 1` folds to `lui`/`lbu %lo` plus a second `lui`/`sb %lo`
 * instead (dimTilePhaseStep1).
 *
 * The texture row call passes the resolveTextHandle result as its fifth argument
 * in place, not through a local: the original keeps that value in $v0 and
 * stores it into the outgoing argument slot in the delay slot of the
 * drawEncodedTextAt `jal`, while the sibling func_801D41EC, which reads the same
 * chain into a local, stores it directly after the first call.
 */
void appendDimRedrawStrip(void) {
  u8* subStep;

  if (frontModeGate == 0) {
    appendFullscreenDimTile();
    subStep = &D_80148652;
    *subStep += 1;
  } else if (D_8014865C != -1) {
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0xA4));
  }
}
