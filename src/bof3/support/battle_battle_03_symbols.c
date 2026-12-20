#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(markBattlerTargetReady, 0x800a9820);
WEAK_SYMBOL_AT(pendingBattlerBitset, 0x801463c2);
WEAK_SYMBOL_AT(stepActiveWorkSequence, 0x8014daec);
WEAK_SYMBOL_AT(setFrontLocalMode, 0x8014ecac);
WEAK_SYMBOL_AT(drawEncodedTextAt, 0x8014f800);
WEAK_SYMBOL_AT(drawGlyphString, 0x80150098);
WEAK_SYMBOL_AT(copyBoundedString, 0x801501e4);
WEAK_SYMBOL_AT(resolveTextHandle, 0x801502d0);
WEAK_SYMBOL_AT(sampleMapHeight, 0x8015477c);
WEAK_SYMBOL_AT(startFrontendSession, 0x8015c088);
WEAK_SYMBOL_AT(requestResourceSelector, 0x8015d71c);
WEAK_SYMBOL_AT(queueFrontendCue, 0x8015df18);
WEAK_SYMBOL_AT(resetLayoutBank, 0x80161808);
WEAK_SYMBOL_AT(drawIconSpriteAt, 0x801644d8);
WEAK_SYMBOL_AT(rebuildFieldRecord, 0x80164a44);
WEAK_SYMBOL_AT(submitPositionEffect, 0x8019651c);
WEAK_SYMBOL_AT(invokeHelper, 0x8019b0ec);
WEAK_SYMBOL_AT(pickRandomLocalId, 0x800a94a8);
WEAK_SYMBOL_AT(pickRandomEnemyId, 0x800a955c);
WEAK_SYMBOL_AT(applyMainLookupRecord, 0x8014dd3c);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(mathBaseDamageAmount, 0x801dcad8);
WEAK_SYMBOL_AT(pickWeightedLocalSlot, 0x801e2e30);
WEAK_SYMBOL_AT(battlerGuardFlagTable, 0x80145fb4);
WEAK_SYMBOL_AT(publishedWorkRecordState, 0x80146250);
WEAK_SYMBOL_AT(rankedOwnerListTable, 0x8014630c);
WEAK_SYMBOL_AT(audioSelectionRecordsTable, 0x80181eb8);
WEAK_SYMBOL_AT(slotTilesHandlersTable, 0x801d0f20);
WEAK_SYMBOL_AT(slotColorsHandlersTable, 0x801d0f2c);
WEAK_SYMBOL_AT(modePhaseHandlersTable, 0x801d0f58);
WEAK_SYMBOL_AT(panelClampHandlersTable, 0x801d0fa0);
WEAK_SYMBOL_AT(panelMessageHandlersTable, 0x801d0fc4);
WEAK_SYMBOL_AT(enemyRecordNameTable, 0x801eb6a4);
WEAK_SYMBOL_AT(enemyStatusModeTable, 0x801eb6af);
