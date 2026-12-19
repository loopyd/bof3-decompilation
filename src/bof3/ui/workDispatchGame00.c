#include "bof3/ui/game00_internal.h"

/* All arguments are identifiers. Each dispatcher reads one work byte and calls
 * one handler from its target-owned table. */
#define DISPATCH_WORK_HANDLER(name, table, field) \
  void NO_SIBLING_CALLS name(void) { \
    table[g_game_work->field](); \
  }

/*
 * @behavior Dispatches the handler table (0x801C80A4) indexed by the
 * work-area byte (work+0x06) through a framed jalr call.
 * @source 0x8019A53C
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkKindTick, workTickHandlerTable, unk_06)

/*
 * @behavior Dispatches the handler table (0x801C80BC) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019A804
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchCoordinateDeltas, coordinateDeltaHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C80F8) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019ADA4
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkMotionStage, workMotionHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C8120) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019B10C
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkReset, workResetHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C812C) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019B364
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkStage, workStageHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C8144) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019C620
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkFlags, workFlagsHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C8154) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019CB94
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkStage2, workStageContinuationTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C8164) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019DDCC
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchActionBranches, actionBranchHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C817C) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x8019DE10
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(callFlags2Table17c, flagShadowHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801C8198) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x8019E264
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(callFlags2Table198, flagAdvanceHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801C81A0) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x8019E424
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkActionStage, workActionHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801C81B0) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x8019E780
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(callFlags2Table1b0, flagLookupHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801C81B8) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x8019E918
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(callFlags2Table1b8, flagClearHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801C81C0) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019EAF4
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchRouteSetup, routeSetupHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C81CC) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019F2CC
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchMovementSetup, movementSetupHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801C81DC) indexed by the
 * work-area byte (work+0x01) through a framed jalr call.
 * @source 0x8019F98C
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchWorkStage3, workActivationHandlerTable, unk_01)

/*
 * @behavior Dispatches the handler table (0x801CD130) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x801B3260
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchSelectionStages, selectionStageHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801CD140) indexed by the
 * work-area byte (work+0x03) through a framed jalr call.
 * @source 0x801B32D0
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchTurnAndCue, turnCueHandlerTable, pad_03)

/*
 * @behavior Dispatches the handler table (0x801CD154) indexed by the
 * work-area byte (work+0x03) through a framed jalr call.
 * @source 0x801B3540
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchPaletteArrival, paletteArrivalHandlerTable, pad_03)

/*
 * @behavior Dispatches the handler table (0x801CD2B0) indexed by the
 * work-area byte (work+0x02) through a framed jalr call.
 * @source 0x801B69C0
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchTintSequence, tintSequenceHandlerTable, flags_02)

/*
 * @behavior Dispatches the handler table (0x801CD2EC) indexed by the
 * work-area byte (work+0x03) through a framed jalr call.
 * @source 0x801B726C
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchTintReset, tintResetHandlerTable, pad_03)

/*
 * @behavior Dispatches the handler table (0x801CD2F4) indexed by the
 * work-area byte (work+0x03) through a framed jalr call.
 * @source 0x801B73B0
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchSequenceFactor, sequenceFactorHandlerTable, pad_03)

/*
 * @behavior Dispatches the handler table (0x801CD310) indexed by the
 * work-area byte (work+0x04) through a framed jalr call.
 * @source 0x801B790C
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchSelectionFade, selectionFadeHandlerTable, field_04)

/*
 * @behavior Dispatches the handler table (0x801CD330) indexed by the
 * work-area byte (work+0x04) through a framed jalr call.
 * @source 0x801B7D00
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchCountdownRamp, countdownRampHandlerTable, field_04)

/*
 * @behavior Dispatches the handler table (0x801CD37C) indexed by the
 * work-area byte (work+0x03) through a framed jalr call.
 * @source 0x801B91CC
 * @status exact
 * @match 100.00
 * @residual none
 */
DISPATCH_WORK_HANDLER(dispatchMotionClear, motionClearHandlerTable, pad_03)
