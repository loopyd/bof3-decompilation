#include "bof3/battle/battle15_internal.h"

/* @behavior Initialises the primary battle selection-grid scratch band at
 * 0x80148570 from the active message-slot work record and the saved
 * group/page/cursor row of the 0x801454F4 table: the head byte, +0x04 and
 * +0x06 are written through the 0x80148570 base, the saved row through its own
 * symbols, and 0x80148584 receives bit 1 of the active selection slot flag word
 * when bit 1 of that word is set and bit 17 is clear.
 * @source 0x80097EC0
 * @status partial
 * @match 70.27
 * @residual 52/74 instructions at the original 296-byte size. The base is
 *   allocated to $t0 instead of $a3; flag/table loads and the final slot load
 *   also differ in scheduling and allocation. The original branch pair and
 *   its bit-mask delay slot match, and no stack frame remains.
 */
void initSelectionGridBand(void) {
  BattleSelectionState *state;
  u8  *active;
  u8   slot;
  u32  flags;
  u32  row_offset;

  state = &battleSelectionState;
  state->first = 1;
  selectionStreamSpanState = 8;
  selectionStreamPhaseState = 2;
  selectionStreamState = 2;
  slot = battleMessageSlotState[5];
  active = activeSelectionSlotState;
  flags = *(u32 *)(active + 0x10);
  selectionGroup = slot;
  /* Name the shared scale so folded table addresses need no orphan slots. */
  row_offset = slot * 3;
  selectionScroll = selectionGridBandTable[row_offset];
  selectionRowSavedState = selectionGridBandTable[row_offset + 1];
  selectionCursorSentinelState = 0xFF;
  selectionBandPhaseState = 2;
  selectionBandOffsetState = 0;
  selectionStateCursor = selectionGridBandTable[row_offset + 2];

  if ((flags & 0x20002u) != 2u) {
    selectionSlotFlagState = 0;
  } else {
    selectionSlotFlagState = flags & 2u;
  }

  state->unk_04 = 0x140;
  state->unk_06 = 0x3F;
  panelClearFlagState = 0;
  selectionRowLimitState = 8;
  selectionPanelModeState = 0;
  shopWorkBlockState = battleMessageSlotState[5];
}
