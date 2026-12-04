#include "bof3/emi/dispatchers.h"

extern void (*D_801F0C10[])(void);
extern void (*D_801F0C24[])(void);

/* @source 0x801EF4C4
 * @behavior Overlay step dispatch: reads the step index at +1 of the
 *           work record published at the scratchpad pointer cell
 *           0x1F800044 and calls that entry of the local step table based at
 *           0x801F0C10 (0x801EF508, 0x801EFBBC, 0x801EF588, 0x801EF5D8,
 *           0x801EF61C). Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, callWorkStepTable, D_801F0C10);

/* @source 0x801EFBBC
 * @behavior Overlay substep dispatch: reads the substep index at +2 of the
 *           work record published at the scratchpad pointer cell
 *           0x1F800044 and calls that entry of the local handler table based
 *           at 0x801F0C24 (0x801EFC00, 0x801EFC4C, 0x801EFD80, 0x801EFE74,
 *           0x801EFF68). This dispatcher is itself entry 1 of the step table
 *           at 0x801F0C10. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, callSubstepHandler, D_801F0C24);
