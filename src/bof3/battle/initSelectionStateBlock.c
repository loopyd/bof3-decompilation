#include "bof3/battle/battle15_internal.h"

/* @source 0x800A8360
 * @behavior Initializes the battle selection state block: the leading byte,
 *   the 0x71/0x72/0x73 and 0x79/0x7A/0x7B/0x7C/0x7D bytes, the 0x74/0x76/0x80
 *   halfwords, and the trailing 0x6C/0xDD/0xDE bytes, in the original store
 *   order.
 * @status partial
 * @match 81.58
 * @residual 31/38 instructions at the original 152-byte size. The original
 *   holds &battleSelectionState in $v1 for stores at offsets 0 and 0x6C and keeps 8 in
 *   $a0. This build folds those accesses into absolute stores, changing the
 *   base and constant register allocation from the first instruction.
 */
void initSelectionStateBlock(void)
{
    BattleSelectionState *state;
    u8 one;
    u8 eight;

    state = &battleSelectionState;
    one = 1;
    eight = 8;
    state->first = one;
    selectionStreamPhaseState = one;
    selectionStreamState = 2;
    selectionCursorSentinelState = 0xFF;
    panelBandX = -0xAA;
    selectionStreamSpanState = eight;
    selectionGroup = 0;
    selectionScroll = 0;
    selectionStateCursor = 0;
    selectionBandOffsetState = 0;
    selectionRowSavedState = 0;
    panelBandY = 0x3F;
    state->field_6C = 0;
    selectionRowLimitState = eight;
    selectionPanelModeState = 0;
}
