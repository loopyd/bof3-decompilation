#include "bof3/world/area03004_internal.h"

/* @source 0x801DCDB8
 * @behavior AREA030 scratch work-record handler (entry 1 of the 0x801E22F0 handler table
 * dispatched through scratch byte 4): it first decodes the shared pad state
 * GAME_FRONT_PAD_STATE masked by 0x5000 through decodePadDirection and submits the fixed
 * drawEncodedTextAt call (0x1D, 0x14, 0, 0xFF, 0x80010000 + the
 * main-executable halfword flaggedTextOffsetState while bit 0 of the shared panel flag
 * byte panelFlagState is set, else unflaggedTextOffsetState). While the pad state shares a bit
 * with the cancel mask padCancelMaskState it plays cue 0x106, publishes 0xFFFF into
 * the main-executable halfword D_801442AC, sets bit 0x80 of the panel flag
 * byte, decrements byte 3 of the work record published at the scratchpad
 * cursor 0x1F800044 and clears that record's dispatch byte 4, then returns.
 * While it shares a bit with the confirm mask confirmPadMaskState it plays cue 0x103,
 * sets bit 2 of the panel flag byte and advances dispatch byte 4, which
 * selects entry 2 of the same table. While the decoded direction carries the
 * 0x5000 bits it plays cue 0x100, toggles bit 0 of the panel flag byte,
 * toggles the shared state byte panelPhaseState against 7 and steps dispatch byte 4
 * back to entry 0. Unless bit 0x80 of the panel flag byte is set, it then
 * publishes into D_801442AC the selected record index byte lowerEquipmentIndexState (flag
 * bit 0 set) or upperEquipmentIndexState (flag bit 0 clear) plus four, or 0xFFFF while that
 * index byte is zero, and finally submits drawCursorMarker with (0x1C, flag bit 0
 * scaled by 16 plus 0x58, 0).
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishSelectedValuePad(void) {
  u16* pad;
  u8* work;
  u8* flag;
  u8 index;
  s32 direction;

  pad = &GAME_FRONT_PAD_STATE;
  direction = decodePadDirection(*pad & 0x5000);
  if (*pad & padCancelMaskState) {
    u16 cancelValue;
    queueFrontendCue(0x106);
    do {
      cancelValue = 0xFFFF;
    } while (0);
    flag = &panelFlagState;
    selectedRecordValueState = cancelValue;
    work = scratchpadWorkPointer;
    *flag = *flag | 0x80;
    work[3] = work[3] - 1;
    scratchpadWorkPointer[4] = 0;
    return;
  }
  if (*pad & confirmPadMaskState) {
    queueFrontendCue(0x103);
    work = scratchpadWorkPointer;
    flag = &panelFlagState;
    *flag = *flag | 2;
    work[4] = work[4] + 1;
  } else if (direction & 0x5000) {
    queueFrontendCue(0x100);
    flag = &panelFlagState;
    *flag = *flag ^ 1;
    panelPhaseState ^= 7;
    scratchpadWorkPointer[4]--;
  }
  if ((panelFlagState & 1u) == 0u) {
    drawEncodedTextAt(0x1Du, 0x14, 0, 0xFFu, 0x80010000u + (u32)unflaggedTextOffsetState);
  } else {
    drawEncodedTextAt(0x1Du, 0x14, 0, 0xFFu, 0x80010000u + (u32)flaggedTextOffsetState);
  }
  if ((panelFlagState & 0x80) == 0) {
    if ((panelFlagState & 1u) == 0u) {
      index = upperEquipmentIndexState;
      selectedRecordValueState = index ? index + 4 : 0xFFFF;
    } else {
      index = lowerEquipmentIndexState;
      selectedRecordValueState = index ? index + 4 : 0xFFFF;
    }
  }
  drawCursorMarker(0x1Cu, (u16)(((u32)(panelFlagState & 1u) << 4) + 0x58u), 0);
}
