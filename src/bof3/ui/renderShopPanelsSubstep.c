#include "bof3/ui/shop00_internal.h"

/* @source 0x801D3FD4
 * @behavior shop UI sub-step handler at entry 4 of the sub-step table
 *           panelStripPhaseTable, which the dispatcher func_801D3AA8 selects with the UI
 *           sub-step byte D_80148652: draws the three-row selector panel through
 *           renderRowSelectorPanel at the fixed origin (0x6E, 0x4C), emits
 *           the shop panel strip through renderPanelStrip with the fixed panel
 *           arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM CLUT-bank byte
 *           clutBank as the fifth argument, draws the money panel through
 *           drawShopMoneyPanel at (0x62, 0x28) with the constant 0 and the
 *           main-RAM value partyMoney when the saved-state byte D_8014865C is
 *           not the -1 sentinel, then submits the texture row 0x1C at row 0x16
 *           through drawEncodedTextAt with the constant 0xFF as the fourth argument
 *           and the value returned by resolveTextHandle(0xA2) as the fifth. When
 *           the shared pad-state halfword GAME_FRONT_PAD_STATE is nonzero it finally
 *           steps the UI sub-step byte D_80148652 back by one; a clear halfword
 *           leaves that byte untouched.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The sub-step byte is decremented through a bare symbol expression
 * (`D_80148652 = D_80148652 - 1`), not through a named pointer: the original
 * reads the byte with `lui` plus `lbu %lo(D_80148652)` and writes it back with
 * a second `lui $at` plus `sb %lo`. That is the folded form the exact sibling
 * retreatPanelStripStep emits for the same cell (`D_80148652 = D_80148652 + 1`), while
 * the pointer form of advanceUiSubstep and appendDimTileOrRedrawPanelStrip
 * keeps one materialized address.
 *
 * The resolveTextHandle result is passed in place as the fifth argument of
 * drawEncodedTextAt instead of through a local: the original keeps it in $v0 and
 * stores it into the outgoing argument slot in the `drawEncodedTextAt` delay slot,
 * the same shape as appendDimTileOrRedrawPanelStrip.
 */
void renderShopPanelsSubstep(void) {
  renderRowSelectorPanel(0x6E, 0x4C);
  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  if (D_8014865C != -1) {
    drawShopMoneyPanel(0x62, 0x28, 0, partyMoney);
  }
  drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0xA2));
  if (GAME_FRONT_PAD_STATE != 0) {
    D_80148652 = D_80148652 - 1;
  }
}
