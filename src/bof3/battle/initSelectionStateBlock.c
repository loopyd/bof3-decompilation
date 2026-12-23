#include "bof3/battle/battle15_internal.h"

/* @source 0x800A8360
 * @behavior Initializes the battle selection stream, cursor and panel position,
 *   clears the saved row and sets the row limit to eight.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initSelectionStateBlock(void)
{
    u8 *state;
    u8 one;
    u8 eight;

    state = (u8 *)&battleSelectionState;
    one = 1;
    eight = 8;
    state[0] = one;
    selectionStreamSpanState = eight;
    selectionStreamPhaseState = one;
    selectionStreamState = 2;
    selectionCursorSentinelState = 0xFF;
    panelBandX = -0xAA;
    selectionGroup = 0;
    selectionScroll = 0;
    selectionStateCursor = 0;
    selectionBandOffsetState = 0;
    selectionRowSavedState = 0;
    panelBandY = 0x3F;
    state += 0x6C;
    *state = 0;
    selectionRowLimitState = eight;
    selectionPanelModeState = 0;
}
