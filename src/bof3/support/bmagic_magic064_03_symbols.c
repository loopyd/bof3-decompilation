#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateAdvancePhaseInvoke, 0x801f0e90);
WEAK_SYMBOL_AT(dispatchWorkHandler, 0x801eecfc);
WEAK_SYMBOL_AT(statePublishRecordCue, 0x801eed7c);
WEAK_SYMBOL_AT(stateApplyRecordView, 0x801eeea8);
WEAK_SYMBOL_AT(stateQueueSlotCue, 0x801eeff8);
WEAK_SYMBOL_AT(stateQueueRecordCopy, 0x801ef0e0);
WEAK_SYMBOL_AT(stateRaiseRecordFlag, 0x801ef20c);
WEAK_SYMBOL_AT(stateRampPieceLevel, 0x801ef3c8);
WEAK_SYMBOL_AT(stateAwaitHelperAdvance, 0x801ef570);
WEAK_SYMBOL_AT(stateRestoreSavedView, 0x801ef5fc);
WEAK_SYMBOL_AT(stateReleaseQueuedSlots, 0x801ef69c);
WEAK_SYMBOL_AT(callDispatchPieceStage, 0x801ef7f8);
WEAK_SYMBOL_AT(setupBattlerPieces, 0x801ef8f4);
WEAK_SYMBOL_AT(stateAdvanceSharedRecord, 0x801f001c);
WEAK_SYMBOL_AT(stateUpdateWorkRecords, 0x801f009c);
WEAK_SYMBOL_AT(stateAdvanceRecordMotion, 0x801f05a4);
WEAK_SYMBOL_AT(renderGouraudLine, 0x801f0b8c);
WEAK_SYMBOL_AT(stateAwaitSequenceReady, 0x801f0cbc);
WEAK_SYMBOL_AT(renderSpritePiece, 0x801f0eec);
WEAK_SYMBOL_AT(submitBattleRecord, 0x80196718);
