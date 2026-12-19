#include "bof3/ui/game00_internal.h"

/*
 * @behavior Runs updateWorldSceneFrame, advanceSharedWorkRecords, runWorkRecordServices,
 * stateActiveGameRecords, publishActiveWorkRecord and finishFrameServices in order, then
 * calls func_80158C80 and dispatchShopUiState. Takes no arguments and returns no
 * value.
 * @source 0x80199398
 * @status exact
 * @match 100.00
 * @residual none
 */
void runFrameServices(void)
{
    updateWorldSceneFrame();
    advanceSharedWorkRecords();
    runWorkRecordServices();
    stateActiveGameRecords();
    publishActiveWorkRecord();
    finishFrameServices();
    func_80158C80();
    dispatchShopUiState();
}
