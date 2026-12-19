#include "bof3/emi/dispatchers.h"

extern void (*publishWorkBaseSeed[])(void);
extern void (*stateStepHandlerTable[])(void);
extern void (*scratchModeSelectTable[])(void);
extern void (*gridModeHandlerTable[])(void);

/* @behavior dispatches the scratch mode byte at offset 1 through the local
 * handler table at 0x801F5114.
 * @source 0x801F341C
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, dispatchAdvanceMode, publishWorkBaseSeed);

/* @behavior dispatches through the local handler table selected by scratchpad
 * state byte `0x02`.
 * @source 0x801F34C8
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchState02, stateStepHandlerTable);

/* @behavior dispatches the scratch mode byte at offset 1 through the local
 * handler table at 0x801F51AC.
 * @source 0x801F4178
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, dispatchScratchModeSelect, scratchModeSelectTable);

/* @behavior dispatches the scratch mode byte at offset 1 through the local
 * handler table at 0x801F51D0.
 * @source 0x801F45CC
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, dispatchGridMode, gridModeHandlerTable);
