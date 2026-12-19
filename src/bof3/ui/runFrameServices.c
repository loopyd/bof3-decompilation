#include "bof3/ui/game00_internal.h"

/*
 * @behavior Runs func_801527E4, func_8015A758, runWorkRecordServices,
 * stateActiveGameRecords, publishActiveWorkRecord and func_8014BA54 in order, then
 * calls func_80158C80 and dispatchShopUiState. Takes no arguments and returns no
 * value.
 * @source 0x80199398
 * @status exact
 * @match 100.00
 * @residual none
 */
void runFrameServices(void)
{
    func_801527E4();
    func_8015A758();
    runWorkRecordServices();
    stateActiveGameRecords();
    publishActiveWorkRecord();
    func_8014BA54();
    func_80158C80();
    dispatchShopUiState();
}
