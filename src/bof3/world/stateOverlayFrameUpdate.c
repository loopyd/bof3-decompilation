#include "bof3/world/area03004_internal.h"

/* @behavior AREA030 overlay per-frame entry: publishes the shared active work
 * area through func_80199440, dispatches the area work records through
 * callActiveUpdateLevels and then runs the shared frame-service chain updateWorldSceneFrame,
 * func_801BDAB8, stateScrollActiveRecords, publishActiveWorkRecord and finishFrameServices in that order
 * (runFishingFrameServices is that same five-call chain on its own). The
 * GAME.EMI entry-0 front-end substate-4 handler func_801984E8 invokes it once per
 * frame (direct jal at 0x80198578) after installing the overlay draw-move
 * primitive and before it advances the frontPhaseIndexState sub-state counter.
 * @source 0x801E0BD0
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateOverlayFrameUpdate(void) {
    func_80199440();
    callActiveUpdateLevels();
    updateWorldSceneFrame();
    func_801BDAB8();
    stateScrollActiveRecords();
    publishActiveWorkRecord();
    finishFrameServices();
}
