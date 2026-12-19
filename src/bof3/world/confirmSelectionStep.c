#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 selection-confirm step: requests the shared selection
 * effect 9 through func_8014D8D4 and cue 0x204 through queueFrontendCue, stores
 * the AREA030 mode 7 in the shared mode byte and 3 in its companion byte
 * 0x8014419E, advances the shared selection counter byte 0x80144199 and
 * dispatch byte 3 of the scratch work record published at the scratchpad
 * cursor 0x1F800044, then releases the shared hold through advanceFrontWorkSequence.
 * @source 0x801DDDBC
 * @status exact
 * @match 100.00
 * @residual none
 */
void confirmSelectionStep(void) {
  u8* work;

  func_8014D8D4(9u);
  queueFrontendCue(0x204u);
  selectionMode = 7u;
  selectionPhaseState = 3u;
  selectionCount = (u8)(selectionCount + 1u);
  work = WORLD00_AREA030_SCRATCH_PTR;
  work[3] = (u8)(work[3] + 1u);
  advanceFrontWorkSequence();
}
