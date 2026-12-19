#include "bof3/ui/shop00_internal.h"

/* @source 0x801E0F78
 * @behavior Rebuilds the shop list/state: clears the counter byte fieldIndexCountState
 *           and refills the eight slots of the overlay list shopFieldIndexTable with
 *           the indices of the 0xA4-byte field records at fieldRecordFlagTable whose low
 *           bit is set, then rewrites the shop UI state block (uiWorkRowState then
 *           uiOwnerModeState, the head pair uiWorkCursorState/uiWorkHeadState through a pointer
 *           anchored at uiWorkCursorState and stepped down by one, then
 *           panelBaseXState..menuRaisedFlagState) and, when the byte result of
 *           querySharedSelector(0xF) is zero, the second state block at
 *           backupPanelFlagState..0x8014840E. Called by the phase advance handler
 *           rebuildListPhaseStep with no arguments.
 * @status partial
 * @match 92.66
 * @residual 101/109 insns (436 bytes) match; the first live difference is the head state-block store order, where the original emits sb 0(v0) for uiWorkCursorState before the uiWorkRowState/uiOwnerModeState stores while this spelling emits it after them, plus the -0x14 pair landing in v0 instead of a0 and its two schedule knock-ons
 */
/* Residual detail (one lever per live diff; the loop, prologue, epilogue and
 * every other store are exact, and the size/frame/instruction count match):
 *   - the head pair must go through a base register: the pointer needs a
 *     non-address use, so `base -= 1;` keeps the register live and the compiler
 *     folds the decrement into the -1 store offset (lui+addiu v0 = 0x80148331,
 *     sb 0(v0)/sb -1(v0), matching the original);
 *   - the uiWorkRowState/uiOwnerModeState stores are ordered before the base store here
 *     because that is what fixes the constant allocation: with the store order
 *     the original emits, 7 and 2 land in s1/s0 instead of s0/s1 (93/109);
 *     both spellings are reordered independent statements, no aid is used;
 *   - tried and rejected: plain &uiWorkCursorState / uiWorkHeadState+1 / uiWorkHeadState[1] /
 *     (u32)-cast / FIELD_REF / integer-address forms (all fold the pair to
 *     per-store %hi/%lo), a two-pointer formulation, all four stores through
 *     the base, and declaring the constants as local variables (that one moved
 *     the first difference to the function head);
 *   - a volatile pointee reproduces the base register but is not evidence-backed
 *     for this plain-RAM state block, so it is not retained;
 *   - next opt-in rung: a per-object compiler/cse probe (flag-search or
 *     compiler-variants) for the remaining allocator tie-break, which is not
 *     authorized for this mission.
 */
void rebuildShopListState(void) {
  u8* base;
  u8  i;
  u32 offset;

  fieldIndexCountState = 0;
  for (i = 0; i < 8; i++) {
    offset = i * 0xA4;
    if ((fieldRecordFlagTable[offset] & 1) != 0) {
      shopFieldIndexTable[fieldIndexCountState++] = i;
    }
  }
  base = &uiWorkCursorState;
  uiWorkRowState = 0;
  uiOwnerModeState = 2;
  base[0] = 7;
  base -= 1;
  base[0] = 1;
  panelBaseXState = 0x14;
  listPanelRowState = 0xFF;
  listPanelXState = 0x70;
  panelBaseYState = -0x14;
  listPanelYState = -0x14;
  selectedBankIndexState = 0;
  listPanelKindState = 7;
  listPanelParamState = 2;
  listPanelStepState = 2;
  listPanelModeState = 1;
  listPanelColumnState = 4;
  panelRowCountState = 7;
  panelColumnCountState = 3;
  menuRaisedFlagState = 4;
  cursorVisibleFlagState = 0;
  if ((u8)querySharedSelector(0xF) == 0) {
    backupRowOffsetState = 0x12;
    backupPanelXState = 0x140;
    backupRowCountState = 7;
    backupPanelModeState = 2;
    backupPanelFlagState = 1;
    backupPanelYState = 0x26;
  }
}
