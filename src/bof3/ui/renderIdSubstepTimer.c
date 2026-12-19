#include "bof3/ui/shop00_internal.h"

/* @source 0x801D543C
 * @behavior shop UI sub-step handler at table entry 0x0C of the sub-step
 *           handler table valuePanelSubstepTable, which dispatchUiSubTable1 dispatches with the
 *           UI sub-step byte D_80148652 as index. It switches on the main-RAM
 *           panel action id D_8018E228 and selects one icon handle and one
 *           next sub-step per action, then arms that sub-step when the player
 *           presses the pad or when the action 8/10 phase timer runs out.
 *           Actions 1, 3, 4, 6, 7 and 0x0B, and every action outside 1
 *           through 0x0B, publish the icon handle through the shared tail:
 *           the shop panel strip through renderPanelStrip with the fixed panel
 *           arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM CLUT-bank
 *           byte clutBank, then the texture row 0x1C at row 0x16 through
 *           drawEncodedTextAt with resolveTextHandle(handle + 0x85) as the fifth
 *           argument. Action 2 does the same with the handle 0x89 but first
 *           clears the overlay byte D_801E607C and the work-block byte
 *           chargeArmedState and arms the sub-step 0xF. Actions 5 and 9 emit the
 *           panel strip, submit resolveTextHandle(0x97) or resolveTextHandle(0x95),
 *           draw the sliding value panel through drawShopValuePanel at (0x62,
 *           0x4C) with the overlay flag byte valuePanelVariantState, the main-RAM byte
 *           D_8018E260 and the variant constant 1, and then publish the panel
 *           record state: the entry count saveRecordCountState with 3, the
 *           remaining-capacity byte saveListCapacityState with 0xF, the work-block byte
 *           chargeArmedState with 0, the selected-slot byte saveSlotCursorState with 0 and
 *           the three 0xFF slot bytes of the panel records at D_801E60E5,
 *           D_801E60C9 and panelRecordSlotState, before arming the sub-step 8. Actions 8
 *           and 0x0A emit the strip, submit resolveTextHandle(0x8F) or
 *           resolveTextHandle(0x96), draw the panel row through
 *           func_801D67B0(0x20, 0x30, 0), set the overlay bytes panelCancelFlagState and
 *           panelConfirmGateState and arm the sub-step 0x0B. Action 0x0B emits the strip,
 *           submits resolveTextHandle(0x8B), draws the panel row through
 *           func_801D67B0(0x20, 0x30, 0) and arms the sub-step 8. The armed
 *           sub-step stays 0x12 for the shared tail. A nonzero shared pad
 *           state GAME_FRONT_PAD_STATE arms it at once; a clear pad state arms it only
 *           for the action ids 8 and 0x0A, and only once the frame timer
 *           phaseTimer it counts down reaches zero. Every arm clears
 *           phaseTimer, plays the accept cue 0x104 through queueFrontendCue
 *           unless the action id is 8 or 0x0A, and stores the selected
 *           sub-step into D_80148652. Takes no arguments and returns nothing.
 *
 * Name evidence: the payload word at D_801E533C holds this address, so the
 * entry is 0x0C of the sub-step handler table valuePanelSubstepTable that
 * dispatchUiSubTable1 dispatches, and the body draws the shop panel state each arm
 * selects from the panel action id D_8018E228 before it arms the UI sub-step
 * byte D_80148652 from that same arm. The payload names this body from that
 * one table word and from no jal, and the table entry carries no prototype, so
 * every argument and callee role inside the arms stays structural.
 *
 * Shape: the eleven arms are written out in full because the original carries
 * each arm whole, and the two shared tails are the compiler's own merge of the
 * identical suffixes rather than labels in the source: actions 5 and 9 merge at
 * resolveTextHandle, actions 8 and 0x0A merge there too, and the earlier arm of each
 * pair keeps its jump. The switch's eleven-word jump table sits in the payload
 * header at 0x801D0C3C and is placed by this target's
 * [[matching.section_placements]] row for the .rodata section. The three panel
 * record slot bytes beyond panelRecordSlotState have no map row, so this target declares
 * them at their own addresses beside it.
 *
 * The icon handle local is the switch's only carried value and stays zero for
 * the arms that publish their own texture, which is what skips the shared
 * tail; the sub-step local starts at 0x12 and every arm that changes it writes
 * the whole value. The countdown reaches the timer through a pointer, as its
 * two countdown siblings do: the original materializes the phaseTimer address
 * once into one register and reads and writes through that base, while a direct
 * access to the volatile cell folds the symbol into both instructions and
 * measures 209 of 213 instructions. The two action-id tests keep the orders the
 * original shows, 0x0A before 8 in the countdown gate and 8 before 0x0A in the
 * cue gate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderIdSubstepTimer(void) {
  s32 iconHandle;
  u8 nextSubstep;
  volatile u8* timer;
  u8 value;

  iconHandle = 0;
  nextSubstep = 0x12;
  switch (D_8018E228) {
  case 1:
    iconHandle = 3;
    break;
  case 2:
    iconHandle = 4;
    D_801E607C = 0;
    chargeArmedState = 0;
    nextSubstep = 0xF;
    break;
  case 3:
    iconHandle = 5;
    break;
  case 4:
    iconHandle = 6;
    break;
  case 5:
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    nextSubstep = 8;
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x97));
    drawShopValuePanel(0x62, 0x4C, valuePanelVariantState, D_8018E260, 1);
    saveRecordCountState = 3;
    saveListCapacityState = 0xF;
    chargeArmedState = 0;
    saveSlotCursorState = 0;
    D_801E60E5 = 0xFF;
    D_801E60C9 = 0xFF;
    panelRecordSlotState = 0xFF;
    break;
  case 6:
    iconHandle = 7;
    break;
  case 7:
    iconHandle = 8;
    break;
  case 8:
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    nextSubstep = 0xB;
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x8F));
    func_801D67B0(0x20, 0x30, 0);
    panelCancelFlagState = 1;
    panelConfirmGateState = 1;
    break;
  case 9:
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    nextSubstep = 8;
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x95));
    drawShopValuePanel(0x62, 0x4C, valuePanelVariantState, D_8018E260, 1);
    saveRecordCountState = 3;
    saveListCapacityState = 0xF;
    chargeArmedState = 0;
    saveSlotCursorState = 0;
    D_801E60E5 = 0xFF;
    D_801E60C9 = 0xFF;
    panelRecordSlotState = 0xFF;
    break;
  case 10:
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    nextSubstep = 0xB;
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x96));
    func_801D67B0(0x20, 0x30, 0);
    panelCancelFlagState = 1;
    panelConfirmGateState = 1;
    break;
  case 11:
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    nextSubstep = 8;
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x8B));
    func_801D67B0(0x20, 0x30, 0);
    break;
  default:
    iconHandle = 9;
    break;
  }
  if (iconHandle != 0) {
    renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(iconHandle + 0x85));
  }
  if (GAME_FRONT_PAD_STATE == 0) {
    if (D_8018E228 != 10 && D_8018E228 != 8) {
      return;
    }
    timer = &phaseTimer;
    value = *timer - 1;
    *timer = value;
    if (value != 0) {
      return;
    }
  }
  phaseTimer = 0;
  if (D_8018E228 != 8 && D_8018E228 != 10) {
    queueFrontendCue(0x104);
  }
  D_80148652 = nextSubstep;
}
