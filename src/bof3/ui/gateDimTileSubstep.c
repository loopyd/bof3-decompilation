#include "bof3/ui/shop00_internal.h"

/* @source 0x801DE88C
 * @behavior sub-step handler reached as entry 0 of the phase table
 *           dimTileSubstepTable (indexed by the UI sub-step byte D_80148652): when the
 *           global gate halfword frontModeGate is clear it appends the fullscreen
 *           dim tile, re-arms phaseTimer with 2 and advances the UI sub-step
 *           byte D_80148652 by one; when the gate is set it calls
 *           renderShopListCursors instead and leaves phaseTimer
 *           and D_80148652 untouched.
 * @status exact
 * @match 100.00
 * @residual none
 */
void gateDimTileSubstep(void) {
  u8 previous;

  if (frontModeGate == 0) {
    appendFullscreenDimTile2();
    /* The original reads the sub-step byte before the phaseTimer store and
     * writes it back incremented afterwards (sibling shape:
     * statePhaseSavedPhase). */
    previous = D_80148652;
    phaseTimer = 2;
    D_80148652 = previous + 1;
  } else {
    renderShopListCursors();
  }
}
