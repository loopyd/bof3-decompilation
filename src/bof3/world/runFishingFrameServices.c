#include "bof3/world/area03004_internal.h"

/* @behavior runs the shared frame-service chain of the AREA030 overlay frame:
 * updateWorldSceneFrame, func_801BDAB8, stateScrollActiveRecords, publishActiveWorkRecord and finishFrameServices
 * are called in that order and the function returns. The GAME.EMI entry-0
 * front-end substate-4 handler func_801985C8 calls it inside both of its wait
 * loops (direct jals at 0x80198614 and 0x80198694, each loop iteration followed
 * by func_8014B87C(1)); stateOverlayFrameUpdate runs the same five services
 * after its own work-area publish and 0x1E-record dispatch.
 * @source 0x801E0C40
 * @status exact
 * @match 100.00
 * @residual none
 */
void runFishingFrameServices(void) {
    updateWorldSceneFrame();
    func_801BDAB8();
    stateScrollActiveRecords();
    publishActiveWorkRecord();
    finishFrameServices();
}
