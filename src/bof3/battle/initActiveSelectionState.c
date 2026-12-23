#include "bof3/battle/battle15_internal.h"

/* @behavior Initialises the active battle selection state at 0x80148570 from
 * the active message-slot work record: the state head byte and its byte +0x6C
 * are written through the 0x80148570 base, every other state byte through its
 * own symbol, and bit 1 of the active selection slot's flag word +0x10 is
 * stored into 0x80148584.
 * @source 0x80097FE8
 * @status partial
 * @match 72.92
 * @residual 35/48 instructions at the original 192-byte size. The head and
 *   +0x6C stores fold into symbol-relative stores instead of sharing $a0.
 *   The active slot and span registers differ, the first work byte loads
 *   before the stream stores, and the shop byte store moves to the end.
 */
void initActiveSelectionState(void) {
  BattleSelectionState *sel;
  u8 *work;
  u8 *active;
  u8 value;
  u8 eight;
  u32 flags;

  sel = &battleSelectionState;
  eight = 8;
  sel->first = 1;
  work = battleMessageSlotState;
  value = work[5];
  active = activeSelectionSlotState;
  selectionStreamSpanState = eight;
  selectionStreamPhaseState = 2;
  selectionStreamState = 2;
  selectionScroll = 2;
  selectionCursorSentinelState = 0xFF;
  selectionBandPhaseState = 2;
  selectionBandOffsetState = 0;
  selectionGroup = value;
  flags = *(u32 *)(active + 0x10);
  panelBandX = 0x140;
  panelBandY = 0x3F;
  selectionSlotFlagState = (s16)(flags & 2);
  shopWorkBlockState = work[5];
  sel->field_6C = 0;
  selectionRowLimitState = eight;
  selectionPanelModeState = 0;
}
