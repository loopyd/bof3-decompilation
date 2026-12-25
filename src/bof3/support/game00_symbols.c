#include "bof3/symbols.h"

WEAK_SYMBOL_AT(dispatchShopUiState, 0x801D0EA0);
/* ---- Shared scratchpad pointer cell ---- */
WEAK_SYMBOL_AT(g_game_work, 0x1F800044);
WEAK_SYMBOL_AT(scratchpadTypeFlagsTable, 0x1f800000);

/* ---- Entry table (main exe data segment, ref'd by overlay) ---- */
WEAK_SYMBOL_AT(recordTable, 0x80143fc8);
WEAK_SYMBOL_AT(workStateHandlerTable, 0x80195ed4);

/* ---- Original Game00 ASM entry; no C prototype or emitted body ---- */
WEAK_SYMBOL_AT(callActiveGameKind, 0x801a061c);

/* ---- Main-RAM bitmap geometry (main exe data segment, ref'd by overlay) ---- */
WEAK_SYMBOL_AT(stampRowStride, 0x80104000);
WEAK_SYMBOL_AT(mapHeightState, 0x80104001);

/* ---- Palette work data ---- */

/* Shared clut bank byte of the resident executable; read signed by the
 * overlay UI (lb) and bound here so isolated gates and builds resolve. */
WEAK_SYMBOL_AT(clutBank, 0x80144952);

WEAK_SYMBOL_AT(D_80037800, 0x80037800);
WEAK_SYMBOL_AT(workRecordCursorState, 0x80146884);
WEAK_SYMBOL_AT(workRecordTable, 0x80146888);
WEAK_SYMBOL_AT(workRecordAnimationTable, 0x801468fc);
WEAK_SYMBOL_AT(selectedRecordPointerTable, 0x8017f974);
WEAK_SYMBOL_AT(workCallbackFallbackTable, 0x801c890c);
WEAK_SYMBOL_AT(D_80145BD4, 0x80145bd4);
WEAK_SYMBOL_AT(D_80145D54, 0x80145d54);
WEAK_SYMBOL_AT(D_80145D94, 0x80145d94);
WEAK_SYMBOL_AT(paletteRecordCountTable, 0x801c7ac0);
WEAK_SYMBOL_AT(worldSlotRecordTable, 0x801c7f5c);
WEAK_SYMBOL_AT(worldSlotPointerTable, 0x801c7f70);
WEAK_SYMBOL_AT(worldSlotIdTable, 0x801c7f74);
WEAK_SYMBOL_AT(paletteRecordDivisorTable, 0x801c7ac8);
WEAK_SYMBOL_AT(paletteRecordScaleTable, 0x801c7ad0);
WEAK_SYMBOL_AT(paletteRangeCountTable, 0x801c7ad8);
WEAK_SYMBOL_AT(paletteRangeDivisorTable, 0x801c7ae0);
WEAK_SYMBOL_AT(paletteRangeStrideTable, 0x801c7ae8);

WEAK_SYMBOL_AT(scenarioSubstateHandlerTable, 0x801cd568);
WEAK_SYMBOL_AT(mainStateHandlerTable, 0x801cd570);
WEAK_SYMBOL_AT(spriteRectTable, 0x801cce84);
WEAK_SYMBOL_AT(spriteRectTableAlt, 0x801ccf7c);

WEAK_SYMBOL_AT(frontMainState, 0x80143b90);
WEAK_SYMBOL_AT(effectBusy, 0x80143c40);
WEAK_SYMBOL_AT(pendingRequestActiveState, 0x80146260);
WEAK_SYMBOL_AT(pendingRequestKindState, 0x80146261);
WEAK_SYMBOL_AT(scenarioSubstate, 0x80143f49);
WEAK_SYMBOL_AT(mainHandlerIndexState, 0x80143f4a);
WEAK_SYMBOL_AT(substateFlagState, 0x80143fbc);
/* ---- Work gate pair ANDed before the front-end request path runs ---- */
WEAK_SYMBOL_AT(GAME_FRONT_PAD_STATE, 0x80145aa8);
WEAK_SYMBOL_AT(panelGateMaskState, 0x80145ac0);
/* ---- Gate mask ANDed with the pad state word by adjustPairedValuesMask ---- */
WEAK_SYMBOL_AT(padGateMaskState, 0x80145aba);
WEAK_SYMBOL_AT(publishedWorkRecordState, 0x80146250);
WEAK_SYMBOL_AT(inputRecordFlagTable, 0x80144974);
WEAK_SYMBOL_AT(characterAbilityLevelTable, 0x8014497e);
WEAK_SYMBOL_AT(characterRecordTable, 0x80144968);
WEAK_SYMBOL_AT(fieldRecordIndexTable, 0x80181b10);
WEAK_SYMBOL_AT(D_80146256, 0x80146256);
WEAK_SYMBOL_AT(D_80146258, 0x80146258);
WEAK_SYMBOL_AT(D_8014625A, 0x8014625a);
/* ---- Pending frontend request block written by publishFrontendRequest ---- */
WEAK_SYMBOL_AT(D_80146254, 0x80146254);
WEAK_SYMBOL_AT(pendingRequestCursorState, 0x80146262);
WEAK_SYMBOL_AT(pendingRequestContextState, 0x80146264);
WEAK_SYMBOL_AT(pendingRequestPayloadState, 0x80146268);
WEAK_SYMBOL_AT(workRecordKindTable, 0x80145fbb);
WEAK_SYMBOL_AT(partyStatModifiers, 0x80145fbc);
WEAK_SYMBOL_AT(characterIndexTable, 0x80145fcc);
WEAK_SYMBOL_AT(frontendRouteSelectorState, 0x8014625c);
WEAK_SYMBOL_AT(requestRecordKindTable, 0x801c8380);
WEAK_SYMBOL_AT(modePublishHandlerTable, 0x801cd358);
WEAK_SYMBOL_AT(alternateModePublishTable, 0x801cd374);
WEAK_SYMBOL_AT(D_801490A4, 0x801490a4);
/* ---- World-position step pair mirrored by stepWorldPositionTarget ---- */
WEAK_SYMBOL_AT(worldMirrorXState, 0x801481d8);
WEAK_SYMBOL_AT(worldMirrorYState, 0x801481dc);
WEAK_SYMBOL_AT(worldYStepDirection, 0x80143bb1);
WEAK_SYMBOL_AT(D_801492D8, 0x801492d8);
WEAK_SYMBOL_AT(D_801492DC, 0x801492dc);
WEAK_SYMBOL_AT(renderPairXState, 0x80149308);
WEAK_SYMBOL_AT(D_8014930C, 0x8014930c);
WEAK_SYMBOL_AT(D_8014932C, 0x8014932c);
WEAK_SYMBOL_AT(viewScaleState, 0x8014932e);
WEAK_SYMBOL_AT(D_80146329, 0x80146329);
WEAK_SYMBOL_AT(D_801462E3, 0x801462e3);
WEAK_SYMBOL_AT(D_801462E4, 0x801462e4);
WEAK_SYMBOL_AT(localBattlerCount, 0x801462f0);
WEAK_SYMBOL_AT(D_801462EC, 0x801462ec);
WEAK_SYMBOL_AT(D_80146325, 0x80146325);
WEAK_SYMBOL_AT(D_80145024, 0x80145024);
WEAK_SYMBOL_AT(viewStepState, 0x80149318);
WEAK_SYMBOL_AT(viewDeltaState, 0x80149330);
WEAK_SYMBOL_AT(D_80149333, 0x80149333);
WEAK_SYMBOL_AT(orderTableIndexState, 0x8014933e);
WEAK_SYMBOL_AT(frontRouteParityState, 0x8014933f);
WEAK_SYMBOL_AT(D_801CD954, 0x801cd954);
WEAK_SYMBOL_AT(frontRouteHorizontalTable, 0x801c7b74);
WEAK_SYMBOL_AT(frontRouteVerticalTable, 0x801c7b75);
WEAK_SYMBOL_AT(paletteStageSerial, 0x80145988);
WEAK_SYMBOL_AT(workPaletteRowTable, 0x80039600);
WEAK_SYMBOL_AT(paletteRowTailTable, 0x8003963e);
WEAK_SYMBOL_AT(tableMainLookupRecords, 0x801459f4);
WEAK_SYMBOL_AT(D_8014502C, 0x8014502c);
WEAK_SYMBOL_AT(D_801462E0, 0x801462e0);
WEAK_SYMBOL_AT(D_801462E1, 0x801462e1);
WEAK_SYMBOL_AT(battleDispatchStep, 0x801462e2);
/* ---- Local work record array gate byte (advancePendingWorkRequest) ---- */
WEAK_SYMBOL_AT(partyWorkRecordTable, 0x80145e90);
WEAK_SYMBOL_AT(workRecordGateTable, 0x80145e91);
WEAK_SYMBOL_AT(workRecordTypeTable, 0x80145e92);
WEAK_SYMBOL_AT(frontendRequestSelectorState, 0x80145e93);
WEAK_SYMBOL_AT(workRecordModeTable, 0x80145e94);
WEAK_SYMBOL_AT(recordGameModeTable, 0x80145e98);
WEAK_SYMBOL_AT(D_80145E9B, 0x80145e9b);
WEAK_SYMBOL_AT(recordPosYTable, 0x80145ec0);
WEAK_SYMBOL_AT(sharedPositionXState, 0x80145ec4);
WEAK_SYMBOL_AT(sharedPositionYState, 0x80145ec8);
WEAK_SYMBOL_AT(recordRadiusTable, 0x80145f00);
WEAK_SYMBOL_AT(partyStatusFlagsTable, 0x80145f10);
WEAK_SYMBOL_AT(partyLearnedLevelTable, 0x80145f1a);
WEAK_SYMBOL_AT(characterLevelTable, 0x80145f1e);
WEAK_SYMBOL_AT(sharedPositionDistanceState, 0x80145ece);
WEAK_SYMBOL_AT(D_80145FDB, 0x80145fdb);
WEAK_SYMBOL_AT(countGateFlagState, 0x80145fd1);
WEAK_SYMBOL_AT(D_8014611B, 0x8014611b);
WEAK_SYMBOL_AT(modeGateFlagState, 0x80146111);
WEAK_SYMBOL_AT(D_8014626C, 0x8014626c);
WEAK_SYMBOL_AT(D_8014626D, 0x8014626d);
WEAK_SYMBOL_AT(D_8014626E, 0x8014626e);
WEAK_SYMBOL_AT(D_8014626F, 0x8014626f);
WEAK_SYMBOL_AT(D_80146270, 0x80146270);
WEAK_SYMBOL_AT(D_80148650, 0x80148650);
WEAK_SYMBOL_AT(D_80148651, 0x80148651);
WEAK_SYMBOL_AT(D_80148652, 0x80148652);
WEAK_SYMBOL_AT(D_8014865C, 0x8014865c);
WEAK_SYMBOL_AT(viewGateState, 0x80149332);
WEAK_SYMBOL_AT(routeStepXTable, 0x80181ac0);
WEAK_SYMBOL_AT(worldBoundsRecordTable, 0x80181164);
WEAK_SYMBOL_AT(routeStepYTable, 0x80181ac4);
WEAK_SYMBOL_AT(walkStepXTable, 0x80181b00);
WEAK_SYMBOL_AT(walkStepYTable, 0x80181b01);
WEAK_SYMBOL_AT(movementThresholds, 0x80181B70);
WEAK_SYMBOL_AT(routeOffsetXTable, 0x80181b94);
WEAK_SYMBOL_AT(routeOffsetYTable, 0x80181b98);
WEAK_SYMBOL_AT(workHandlerFactorTable, 0x80181bd4);
WEAK_SYMBOL_AT(D_80181EBA, 0x80181eba);
WEAK_SYMBOL_AT(D_80181EBB, 0x80181ebb);
WEAK_SYMBOL_AT(worldContextSeedTable, 0x801cd224);
WEAK_SYMBOL_AT(abilityObjects, 0x801ca70c);
WEAK_SYMBOL_AT(frontAltCallbackTable, 0x801c7b08);
WEAK_SYMBOL_AT(selectionCallbackTable, 0x801c7b14);
WEAK_SYMBOL_AT(statusPhaseTable, 0x801c7b44);
WEAK_SYMBOL_AT(frontRouteWorkflowTable, 0x801c7b54);
WEAK_SYMBOL_AT(shopPhaseTable, 0x801c7b7c);
WEAK_SYMBOL_AT(fishingPhaseTable, 0x801c7b88);
WEAK_SYMBOL_AT(equipmentPhaseTable, 0x801c7b98);
WEAK_SYMBOL_AT(systemMenuPhaseTable, 0x801c7ba4);
WEAK_SYMBOL_AT(frontWorldTransitionTable, 0x801c7bb0);
WEAK_SYMBOL_AT(scenarioFlagBankTable, 0x80144e88);
WEAK_SYMBOL_AT(g_ScenarioProgress, 0x80146864);
WEAK_SYMBOL_AT(D_8014686C, 0x8014686c);
WEAK_SYMBOL_AT(requestRemapTable, 0x801cd06c);
WEAK_SYMBOL_AT(scenarioState, 0x80146870);
WEAK_SYMBOL_AT(initStreamSlot, 0x80161fdc);
WEAK_SYMBOL_AT(stageSharedPaletteBank, 0x8014e284);
WEAK_SYMBOL_AT(checkAbilityGrant, 0x801651dc);
WEAK_SYMBOL_AT(rebuildFieldRecord, 0x80164a44);
WEAK_SYMBOL_AT(adjustPairedValuesMask, 0x80198f1c);
WEAK_SYMBOL_AT(stepWorldPositionTarget, 0x801990d0);
WEAK_SYMBOL_AT(runFrontWorkServices, 0x801991b8);
WEAK_SYMBOL_AT(commitPendingWorkRequest, 0x801c0f9c);
WEAK_SYMBOL_AT(advanceWorkProjection, 0x801c2538);
WEAK_SYMBOL_AT(scaleEntityView, 0x801c2710);
WEAK_SYMBOL_AT(queryTileForwardUniform, 0x801c3a18);
WEAK_SYMBOL_AT(queryTileBoundaryUniform, 0x801c3b78);
WEAK_SYMBOL_AT(queryForwardTileCodes, 0x801c476c);
WEAK_SYMBOL_AT(queryBoundaryTileCodes, 0x801c48fc);
WEAK_SYMBOL_AT(stepWorkMotionState, 0x801c5474);
WEAK_SYMBOL_AT(initializeWorkRouteSteps, 0x801bedd0);
WEAK_SYMBOL_AT(stateRoutesInitializeTint, 0x801bee5c);
WEAK_SYMBOL_AT(updateWorkRecords, 0x801a06d8);
WEAK_SYMBOL_AT(applyRemapRequest, 0x801b5bdc);
WEAK_SYMBOL_AT(advanceWorkRecordStages, 0x801bf11c);
WEAK_SYMBOL_AT(updateSelectedWorkPosition, 0x801bf8e0);
WEAK_SYMBOL_AT(advanceWorkRecordsSequence, 0x801bfac4);
WEAK_SYMBOL_AT(checkWorkRecordReadiness, 0x801bf78c);
WEAK_SYMBOL_AT(findModeFreeSlot, 0x801bdb7c);
WEAK_SYMBOL_AT(updateWorkRouteIndex, 0x801bb8e8);
WEAK_SYMBOL_AT(resetLayoutBank, 0x80161808);
WEAK_SYMBOL_AT(initFamilyStreamSlot, 0x8016728C);
WEAK_SYMBOL_AT(startSelectionFx, 0x8015d4f8);
WEAK_SYMBOL_AT(stepActiveWorkSequence, 0x8014daec);
WEAK_SYMBOL_AT(selectRouteResource, 0x8015bac4);
WEAK_SYMBOL_AT(stopSelectionFx, 0x8015d404);
WEAK_SYMBOL_AT(yieldCallbackSlotScheduler, 0x8014b87c);
WEAK_SYMBOL_AT(stateSelector, 0x801448ea);
WEAK_SYMBOL_AT(selectionGridBandTable, 0x801454f4);
WEAK_SYMBOL_AT(exeFlagBank, 0x80144f28);
WEAK_SYMBOL_AT(uiMode, 0x801448eb);
WEAK_SYMBOL_AT(exeFlagInitTable, 0x801c84ac);
WEAK_SYMBOL_AT(coordinateApplyHandlerTable, 0x801c80c8);
WEAK_SYMBOL_AT(sharedCallbackHandlerTable, 0x80195f10);
WEAK_SYMBOL_AT(dispatchCallbackHandlerTable, 0x80195f44);
WEAK_SYMBOL_AT(stateHandlerTable, 0x801c84a4);
WEAK_SYMBOL_AT(worldIndexHandlerTable, 0x801c85c4);
WEAK_SYMBOL_AT(recordCallbackHandlerTable, 0x801c85f0);
WEAK_SYMBOL_AT(worldIdHandlerTable, 0x801c86f8);
WEAK_SYMBOL_AT(workKindHandlerTable, 0x801c8090);
WEAK_SYMBOL_AT(panelAccumulationHandlerTable, 0x801c80e0);
WEAK_SYMBOL_AT(workShadowHandlerTable, 0x801c80ec);
/* ---- Four-entry work-flag handler table dispatched by dispatchWorkReady ---- */
WEAK_SYMBOL_AT(workReadyHandlerTable, 0x801cd120);
/* ---- Two-entry work-flag handler table dispatched by
 * callHandlerReadyUpdate ---- */
WEAK_SYMBOL_AT(workHandlerPairTable, 0x801cd1b0);
WEAK_SYMBOL_AT(turnCueHandlerTable, 0x801cd140);
WEAK_SYMBOL_AT(acceptedRecordTypeTable, 0x801cd1c8);
WEAK_SYMBOL_AT(panelDirectionXTable, 0x801cd47c);
WEAK_SYMBOL_AT(panelDirectionYTable, 0x801cd480);
WEAK_SYMBOL_AT(pendingRequestHandlerTable, 0x801cd49c);
WEAK_SYMBOL_AT(workModeRecordTable, 0x801cd4ac);
WEAK_SYMBOL_AT(scenarioSceneHandlerTable, 0x801cd4c0);
WEAK_SYMBOL_AT(scenarioRunHandlerTable, 0x801cd510);
WEAK_SYMBOL_AT(tintResetHandlerTable, 0x801cd2ec);
WEAK_SYMBOL_AT(objectStateHandlerTable, 0x801cd308);
WEAK_SYMBOL_AT(selectionFadeHandlerTable, 0x801cd310);
WEAK_SYMBOL_AT(countdownRampHandlerTable, 0x801cd330);
WEAK_SYMBOL_AT(sequenceFactorHandlerTable, 0x801cd2f4);
WEAK_SYMBOL_AT(tintSequenceHandlerTable, 0x801cd2b0);
WEAK_SYMBOL_AT(workModeHandlerTable, 0x801c88fc);
WEAK_SYMBOL_AT(scriptOpcodeWidthTable, 0x801c87fc);
WEAK_SYMBOL_AT(secondaryModeHandlerTable, 0x801c8904);
WEAK_SYMBOL_AT(panelTaskHandlerTable, 0x801c7bec);
WEAK_SYMBOL_AT(panelStateHandlerTable, 0x801c7c00);
WEAK_SYMBOL_AT(panelUpdateHandlerTable, 0x801c7c0c);
WEAK_SYMBOL_AT(frontEntryHandlerTable, 0x801c7c70);
WEAK_SYMBOL_AT(scenarioHandlerTable, 0x801c8454);

/* ---- Front-end clock bytes advanced by tickFrontendClockCountdowns ---- */
WEAK_SYMBOL_AT(D_80144FC1, 0x80144fc1);
WEAK_SYMBOL_AT(D_80144FC2, 0x80144fc2);
WEAK_SYMBOL_AT(D_80144FC3, 0x80144fc3);
/* ---- Front-end countdown bytes decremented by tickFrontendClockCountdowns ---- */
WEAK_SYMBOL_AT(primaryCountdownHighState, 0x80145554);
WEAK_SYMBOL_AT(primaryCountdownUpperState, 0x80145555);
WEAK_SYMBOL_AT(primaryCountdownLowerState, 0x80145556);
WEAK_SYMBOL_AT(primaryCountdownFrameState, 0x80145557);
WEAK_SYMBOL_AT(secondaryCountdownHighState, 0x80145558);
WEAK_SYMBOL_AT(secondaryCountdownUpperState, 0x80145559);
WEAK_SYMBOL_AT(secondaryCountdownLowerState, 0x8014555a);
WEAK_SYMBOL_AT(secondaryCountdownFrameState, 0x8014555b);

/* ---- Entry-0 context seed table (searched by refreshPendingRequestKind) ---- */
WEAK_SYMBOL_AT(acceptedContextSeedTable, 0x801c8384);
WEAK_SYMBOL_AT(uiModeHandlerTable, 0x801c84bc);
WEAK_SYMBOL_AT(workResetHandlerTable, 0x801c8120);
WEAK_SYMBOL_AT(workStageHandlerTable, 0x801c812c);
WEAK_SYMBOL_AT(workStageContinuationTable, 0x801c8154);
WEAK_SYMBOL_AT(flagLookupHandlerTable, 0x801c81b0);
WEAK_SYMBOL_AT(routeSetupHandlerTable, 0x801c81c0);
WEAK_SYMBOL_AT(movementSetupHandlerTable, 0x801c81cc);
WEAK_SYMBOL_AT(workActivationHandlerTable, 0x801c81dc);

/* Original Game00 ASM entry; no C prototype or emitted body. */
WEAK_SYMBOL_AT(drawFramedTexturedPanel, 0x801AE3F0);
WEAK_SYMBOL_AT(selectFlaggedRowValue, 0x801a0380);
WEAK_SYMBOL_AT(probeIncreasedSpeedRoute, 0x801A1C5C);
WEAK_SYMBOL_AT(probeBaseSpeedRoute, 0x801A1ED8);
WEAK_SYMBOL_AT(testRouteTileClass, 0x801A20F8);
WEAK_SYMBOL_AT(queueHorizontalLine, 0x801AE214);
WEAK_SYMBOL_AT(queueYellowRectangle, 0x801AE2B0);
WEAK_SYMBOL_AT(checkCategoryEligibility, 0x801AF494);
WEAK_SYMBOL_AT(partyRecordStateTable, 0x80145eb9);
WEAK_SYMBOL_AT(workInitHeaderState, 0x80145ebc);
WEAK_SYMBOL_AT(workInitPointerState, 0x80145edc);
WEAK_SYMBOL_AT(finishFrameServices, 0x8014ba54);
WEAK_SYMBOL_AT(updateWorldSceneFrame, 0x801527e4);
WEAK_SYMBOL_AT(advanceSharedWorkRecords, 0x8015a758);
WEAK_SYMBOL_AT(drawCursorMarker, 0x801647c4);
WEAK_SYMBOL_AT(runEntryUpdateSlice, 0x801d0d9c);
