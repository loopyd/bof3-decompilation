#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DC5D4
 * @behavior AREA030 work-record dispatch step, handler 1 of the local table at
 * 0x801E22B0 selected by byte 3 of the scratch work record published at
 * 0x1F800044: while the shared selection gate byte selectionCount holds 3, it
 * calls the frontend effect helper func_8015D404 with (0, 1), queues the
 * frontend cue activateFrontendSelection(0x28, 100, 8), dispatches sound cue 0x203 through
 * queueFrontendCue, requests state 4 from the target-local state helper
 * stateRequestedSelectedModes and advances that record's dispatch byte 3; the shared helper
 * advanceFrontWorkSequence runs unconditionally afterwards and no result is used here.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestState4Cue(void) {
  u8* work;

  if (selectionCount == 3) {
    func_8015D404(0, 1);
    activateFrontendSelection(0x28, 100, 8);
    queueFrontendCue(0x203);
    stateRequestedSelectedModes(4);
    work = scratchpadWorkPointer;
    work[3]++;
  }
  advanceFrontWorkSequence();
}
