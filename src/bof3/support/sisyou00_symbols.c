#include "bof3/ui/sisyou00_internal.h"

/* Main-RAM globals owned by the loaded image. */
WEAK_SYMBOL_AT(encodedTextOffsetTable, 0x80010000);
WEAK_SYMBOL_AT(D_80143BB0, 0x80143bb0);
WEAK_SYMBOL_AT(fairyProgress, 0x801448ec);
WEAK_SYMBOL_AT(clutBank, 0x80144952);
WEAK_SYMBOL_AT(characterRecordTable, 0x80144968);
WEAK_SYMBOL_AT(masterRecordOwnerTable, 0x80144983);
WEAK_SYMBOL_AT(D_80144F59, 0x80144f59);
WEAK_SYMBOL_AT(D_80145024, 0x80145024);
WEAK_SYMBOL_AT(D_80146867, 0x80146867);
WEAK_SYMBOL_AT(slotPanelFlagTable, 0x80146889);
WEAK_SYMBOL_AT(D_80146254, 0x80146254);
WEAK_SYMBOL_AT(masterBaseFlagTable, 0x8014554c);
WEAK_SYMBOL_AT(masterEntryFlagTable, 0x8014554f);
WEAK_SYMBOL_AT(GAME_FRONT_PAD_STATE, 0x80145aa8);
WEAK_SYMBOL_AT(confirmPadMaskState, 0x80145ac2);
WEAK_SYMBOL_AT(padCancelMaskState, 0x80145ac4);
WEAK_SYMBOL_AT(characterIndexTable, 0x80145fcc);
WEAK_SYMBOL_AT(itemNameStrings, 0x801490d8);
WEAK_SYMBOL_AT(sharedTextStrings, 0x801490f8);
WEAK_SYMBOL_AT(masterIndex, 0x801448ed);

/* EMI-local data. */
WEAK_SYMBOL_AT(statDecimalFormat, 0x801d0c04);
WEAK_SYMBOL_AT(stepCounterFormatStrings, 0x801d0c08);
WEAK_SYMBOL_AT(masterListLimitFormat, 0x801d0c10);
WEAK_SYMBOL_AT(masterRowPanelTable, 0x801d3f58);
WEAK_SYMBOL_AT(summaryPanelFillTable, 0x801d3fe8);
WEAK_SYMBOL_AT(summaryCellSpriteTable, 0x801d4014);
WEAK_SYMBOL_AT(summaryPanelBackgroundTable, 0x801d4020);
WEAK_SYMBOL_AT(powerLabel, 0x801d4038);
WEAK_SYMBOL_AT(defenseLabel, 0x801d403c);
WEAK_SYMBOL_AT(intelligenceLabel, 0x801d4040);
WEAK_SYMBOL_AT(agilityLabel, 0x801d4044);
WEAK_SYMBOL_AT(poisonLabel, 0x801d4048);
WEAK_SYMBOL_AT(confusionLabel, 0x801d4050);
WEAK_SYMBOL_AT(iconKindTextureTable, 0x801d4058);
WEAK_SYMBOL_AT(masterGateLimitTable, 0x801d4088);
WEAK_SYMBOL_AT(masterGateBitTable, 0x801d4089);
WEAK_SYMBOL_AT(masterClaimFieldTable, 0x801d4154);
WEAK_SYMBOL_AT(masterActionBaseTable, 0x801d41bc);
WEAK_SYMBOL_AT(masterSlotValueTable, 0x801d4270);
WEAK_SYMBOL_AT(alternateEntryState, 0x801d4284);
WEAK_SYMBOL_AT(modeDispatchTable, 0x801d41e0);
WEAK_SYMBOL_AT(masterBaseStepTable, 0x801d41fc);
WEAK_SYMBOL_AT(entryActionRunTable, 0x801d4204);
WEAK_SYMBOL_AT(entryClaimRunTable, 0x801d421c);
WEAK_SYMBOL_AT(entryReleaseStepTable, 0x801d4240);
WEAK_SYMBOL_AT(entryConfirmStepTable, 0x801d4264);
WEAK_SYMBOL_AT(modeIndex, 0x801d4285);
WEAK_SYMBOL_AT(handlerIndexState, 0x801d4286);
WEAK_SYMBOL_AT(handlerGapLowState, 0x801d4287);
WEAK_SYMBOL_AT(handlerGapHighState, 0x801d4288);
WEAK_SYMBOL_AT(panelSlidePhaseState, 0x801d4289);
WEAK_SYMBOL_AT(entryCursorStepState, 0x801d428a);

/* Main-exe functions called by this overlay. */
WEAK_SYMBOL_AT(decodePadDirection, 0x8014e640);
WEAK_SYMBOL_AT(drawEncodedTextAt, 0x8014f800);
WEAK_SYMBOL_AT(drawStyledTextRun, 0x8014fc90);
WEAK_SYMBOL_AT(drawGlyphString, 0x80150098);
WEAK_SYMBOL_AT(drawFramedTexturedPanel, 0x801ae3f0);
WEAK_SYMBOL_AT(fillFlatRectangle, 0x801aeba0);
WEAK_SYMBOL_AT(drawSpriteRecordTable, 0x801af390);
WEAK_SYMBOL_AT(drawCursorMarker, 0x801647c4);
WEAK_SYMBOL_AT(startFrontendAction, 0x80150224);
WEAK_SYMBOL_AT(testSharedFlagBit, 0x8015b5d4);
WEAK_SYMBOL_AT(setSharedFlagBit, 0x8015b580);
WEAK_SYMBOL_AT(addGroupedEntryQuantity, 0x801650b4);
WEAK_SYMBOL_AT(checkAbilityGrant, 0x801651dc);
WEAK_SYMBOL_AT(game_queue_frontend_cue, 0x8015df18);

/* EMI-local functions. */
WEAK_SYMBOL_AT(updateEntryActionPanel, 0x801d10ac);
WEAK_SYMBOL_AT(renderMasterListRow, 0x801d177c);
WEAK_SYMBOL_AT(renderEntryValueLine, 0x801d1b28);
WEAK_SYMBOL_AT(emitPanelKindSprite, 0x801d23a0);
WEAK_SYMBOL_AT(renderMasterSummaryPanel, 0x801d1444);
WEAK_SYMBOL_AT(renderPanelStrip, 0x801d1e54);
WEAK_SYMBOL_AT(characterLevelGrowthTable, 0x801cb8dc);
WEAK_SYMBOL_AT(abilityRecordTable, 0x801ca70c);
WEAK_SYMBOL_AT(D_80145AD4, 0x80145ad4);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
