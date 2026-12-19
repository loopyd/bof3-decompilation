#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkStep, 0x801eec14);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(markBattlerTargetReady, 0x800a9820);
WEAK_SYMBOL_AT(completeBattlerTarget, 0x800af814);
WEAK_SYMBOL_AT(battleCounterRecordTable, 0x80145bd6);
WEAK_SYMBOL_AT(battleFlagsState, 0x801462e8);
WEAK_SYMBOL_AT(battleSourceRecordState, 0x8014638c);
WEAK_SYMBOL_AT(submitPositionEffect, 0x8019651c);
WEAK_SYMBOL_AT(submitBattleRecord, 0x80196718);
