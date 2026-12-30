#include "bof3/battle/battle15_internal.h"

/* @behavior Initialises the secondary battle selection state at 0x80148570 from
 * the saved group/scroll/cursor bytes of table row 3: the state head byte and
 * its byte +0x6C are written through the 0x80148570 base, the remaining state
 * bytes through their own symbols, and the saved bytes are copied into the
 * state row 0x8014857A..0x8014857C.
 * @source 0x8009AF84
 * @status exact
 * @match 100.00
 * @residual none
 */
void initSecondarySelectionState(void) {
  u8 *sel;
  u8 group;
  u8 scroll;
  u8 cursor;
  u8 eight;

  sel = (u8 *)&battleSelectionState;
  eight = 8;
  *sel = 1;
  sel += 0x6C;
  selectionStreamState = 2;
  group = savedGroup;
  scroll = savedScroll;
  cursor = savedCursor;
  selectionStreamPhaseState = 1;
  selectionStreamSpanState = eight;
  selectionBandPhaseState = 2;
  selectionCursorSentinelState = 0xFF;
  panelBandX = -0xAA;
  selectionBandOffsetState = 0;
  selectionRowSavedState = 0;
  panelBandY = 0x3F;
  selectionGroup = group;
  selectionScroll = scroll;
  selectionStateCursor = cursor;
  *sel = 0;
  selectionRowLimitState = eight;

  selectionPanelModeState = 0;
}
