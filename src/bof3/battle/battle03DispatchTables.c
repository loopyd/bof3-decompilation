#include "bof3/battle/battle03_internal.h"
#include "bof3/emi/dispatchers.h"

/* @behavior dispatches the current local byte-2 state through its handler table.
 * @source 0x801DFA1C
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchLocalSubmission, localSubmissionHandlers);

/* @source 0x801DFBDC
 * @behavior dispatches byte 2 of the scratchpad-resident state object through
 * its handler table.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchCopyOrEffects, copyOrEffectsHandlers);

/* @source 0x801DFC70
 * @behavior loads the non-volatile scratchpad pointer cell at 0x44, uses byte 3
 * of its pointed-to local work as an index, and calls that handler-table entry.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_3, dispatchPendingEffects, pendingEffectHandlers);

/* @behavior dispatches the current local state-2 class byte through its table.
 * @source 0x801E1670
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchState2ClassTable, castVoiceHandlers);

/* @behavior dispatches the current local state-2 event byte through its table.
 * @source 0x801E1B64
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchState2EventTable, scratchEntryHandlers);

/* @behavior dispatches the current local state-2 followup byte through its table.
 * @source 0x801E1CD8
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchState2FollowupTable, effectReadyHandlers);

/* @behavior dispatches the current default-class local byte through its table.
 * @source 0x801E1E7C
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchDefaultClassTable, defaultClassHandlers);

/* @behavior dispatches the current local presentation state-1 byte through its
 * table.
 * @source 0x801E31C8
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, dispatchFrontScriptTable, workStepHandlers);

/* @source 0x801E32AC
 * @behavior dispatches through motionBranchHandlers using byte 2 of the object addressed
 * by the non-volatile scratchpad pointer cell battleWork.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchMotionBranches, motionBranchHandlers);

/* @source 0x801E32F0
 * @behavior dispatches through scratchMotionHandlers using byte 3 of the object addressed
 * by the non-volatile scratchpad pointer cell battleWork.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_3, dispatchScratchMotion, scratchMotionHandlers);

/* @source 0x801E3438
 * @behavior dispatches through offsetMotionHandlers using byte 3 of the object addressed
 * by the non-volatile scratchpad pointer cell battleWork.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_3, dispatchOffsetMotion, offsetMotionHandlers);

/* @source 0x801E3A00
 * @behavior dispatches through effectOrAllocationHandlers using byte 2 of the object addressed
 * by the non-volatile scratchpad pointer cell battleWork.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchEffectOrAllocation, effectOrAllocationHandlers);

/* @source 0x801E3B68
 * @behavior dispatches through clearOrSelectionHandlers using byte two of the non-volatile
 * scratchpad pointer cell at 0x1F800044.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchClearOrSelection, clearOrSelectionHandlers);

/* @source 0x801E4760
 * @behavior loads the non-volatile scratchpad pointer cell at 0x1F800044, then invokes its byte-3-selected handler from the local 0x801EB444 dispatch table
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_3, dispatchMotionIntegration, motionIntegrationHandlers);

/* @source 0x801E4AE8
 * @behavior loads the non-volatile scratchpad pointer cell at 0x1F800044,
 * then invokes the byte-2-selected handler from the local 0x801EB460 table.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchEnemyCue, enemyCueHandlers);

/* @source 0x801E4F64
 * @behavior reads the non-volatile scratchpad pointer cell at 0x1F800044,
 * selects its byte at offset 0x02, and calls that entry of workDecayHandlers.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchWorkDecay, workDecayHandlers);

/* @source 0x801E1990
 * @behavior Dispatches the handler selected by scratchpad slot 0x44 byte 2, then calls stateResetLocalGated.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER_THEN_RESET(EMI_DISPATCH_WORK_BYTE_2, dispatchResetLocalState, localStateResetHandlers, stateResetLocalGated);

/* @source 0x801E4D8C
 * @behavior Dispatches a handler selected by scratchpad work byte +0x02, then calls stateResetEnemyGated.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER_THEN_RESET(EMI_DISPATCH_WORK_BYTE_2, dispatchResetEnemyState, enemyStateResetHandlers, stateResetEnemyGated);
