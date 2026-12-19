#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 work-record pad decision step, the index-1 handler of the
 * record step table at 0x801E2248: when the shared pad state GAME_FRONT_PAD_STATE shares
 * a bit with the mask confirmPadMaskState it clears the shared word confirmPressState, plays
 * sound cue 0x200 through queueFrontendCue, disables the selected-record cue bytes
 * savedSelectionValueState and selectedValueState with 0xFF, requests resource 2 through
 * func_8014D8D4, then restarts the work record published at the scratchpad
 * cursor 0x1F800044 with the position word 0x410000 at offset 0x38, a cleared
 * slide count byte 9 and step byte 3 set to 2. Otherwise, when the pad state
 * shares a bit with the second mask padCancelMaskState and the shared mode byte
 * selectionMode is clear, it clears the shared counter selectionCounterState, stores 1 in the
 * record state byte 2 and returns the record to step 0. The shared helper
 * advanceFrontWorkSequence runs last on every path.
 * @source 0x801DA638
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePadConfirmCancel(void) {
  u16 padMask;
  u8* work;
  u8* stateWork;

  padMask = GAME_FRONT_PAD_STATE;
  if (padMask & confirmPadMaskState) {
    confirmPressState = 0;
    queueFrontendCue(0x200);
    savedSelectionValueState = 0xFF;
    selectedValueState = 0xFF;
    func_8014D8D4(2);
    work = scratchpadWorkPointer;
    *(u32*)(work + 0x38) = 0x410000;
    work[9] = 0;
    scratchpadWorkPointer[3] = 2;
  } else if ((padMask & padCancelMaskState) && selectionMode == 0) {
    do {
      padMask = 1;
    } while (0);
    stateWork = scratchpadWorkPointer;
    selectionCounterState = 0;
    stateWork[2] = padMask;
    scratchpadWorkPointer[3] = 0;
  }
  advanceFrontWorkSequence();
}
