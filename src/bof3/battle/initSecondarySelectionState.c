#include "bof3/battle/battle15_internal.h"

/* @behavior Initialises the secondary battle selection state at 0x80148570 from
 * the saved group/scroll/cursor bytes of table row 3: the state head byte and
 * its byte +0x6C are written through the 0x80148570 base, the remaining state
 * bytes through their own symbols, and the saved bytes are copied into the
 * state row 0x8014857A..0x8014857C.
 * @source 0x8009AF84
 * @status partial
 * @match 63.04
 * @residual 29/46 instructions, 184 bytes. At +0x0000 the original builds
 *   the state base in a0 for stores at 0 and 0x6C. Separate symbol-relative
 *   stores change the load schedule and constant registers.
 */
void initSecondarySelectionState(void) {
  BattleSelectionState *sel;
  u8 group;
  u8 scroll;
  u8 cursor;
  u8 eight;

  sel = &battleSelectionState;
  eight = 8;
  selectionStreamState = 2;
  sel->first = 1;
  selectionBandPhaseState = 2;
  group = savedGroup;
  scroll = savedScroll;
  cursor = savedCursor;
  selectionStreamPhaseState = 1;
  selectionCursorSentinelState = 0xFF;
  panelBandX = -0xAA;
  selectionStreamSpanState = eight;
  selectionRowLimitState = eight;
  selectionBandOffsetState = 0;
  selectionRowSavedState = 0;
  panelBandY = 0x3F;
  selectionGroup = group;
  selectionScroll = scroll;
  selectionStateCursor = cursor;
  sel->field_6C = 0;
  selectionPanelModeState = 0;
}
