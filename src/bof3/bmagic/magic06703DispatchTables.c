#include "bof3/emi/dispatchers.h"

/* Handler pointer runs of this overlay. callWorkStepTable indexes the
 * dispatcher entries at 0x801F04B8 (entries 0..3 of the block); the two
 * four-word sub-runs at 0x801F04C8 and 0x801F04D8 follow inside the same
 * 48-byte row, and the two-word run at 0x801F04E8 is the disjoint row that
 * ends the payload. */
extern void (*stateStepHandlerTable[])(void); /* @source 0x801F04B8 @kind table */
extern void (*stateStepPairTable[])(void); /* @source 0x801F04E8 @kind table */

/* @source 0x801EF2D0
 * @behavior Overlay step dispatch: reads the state byte at +1 of
 *           the work record published at the scratchpad pointer cell
 *           0x1F800044 and calls the handler pointer at that index of the
 *           local handler table based at 0x801F04B8. Takes no
 *           arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, callWorkStepTable, stateStepHandlerTable);

/* @source 0x801F02A0
 * @behavior Overlay step dispatch: reads the state byte at +2 of
 *           the work record published at the scratchpad pointer cell
 *           0x1F800044 and calls the handler pointer at that index of the
 *           local handler table based at 0x801F04E8. Takes no
 *           arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, callStepPairTable, stateStepPairTable);
