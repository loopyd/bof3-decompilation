#include "bof3/bof3.h"

/* Absolute bindings are grouped in the adjacent symbols/*.c translation units. */

WEAK_SYMBOL_AT(scratchpadWorkPointer, 0x1f800044);
WEAK_SYMBOL_AT(stampRowStride, 0x80104000);
WEAK_SYMBOL_AT(mapHeightState, 0x80104001);
WEAK_SYMBOL_AT(frontMainState, 0x80143b90);
WEAK_SYMBOL_AT(D_80143BB0, 0x80143bb0);
WEAK_SYMBOL_AT(D_80143E6C, 0x80143e6c);
WEAK_SYMBOL_AT(selectionContextSeedState, 0x80143f10);
WEAK_SYMBOL_AT(recordTable, 0x80143fc8);
WEAK_SYMBOL_AT(uiMode, 0x801448eb);
WEAK_SYMBOL_AT(fairyProgress, 0x801448ec);
WEAK_SYMBOL_AT(fairySlotIndexState, 0x801448ed);
WEAK_SYMBOL_AT(stampGateRecordId, 0x8014496d);
WEAK_SYMBOL_AT(workGateModeState, 0x801454f2);
WEAK_SYMBOL_AT(workRecordScaleState, 0x80145e99);
WEAK_SYMBOL_AT(scaledPositionXState, 0x80145e9c);
WEAK_SYMBOL_AT(scaledPositionYState, 0x80145ea0);
WEAK_SYMBOL_AT(sharedPositionXState, 0x80145ec4);
WEAK_SYMBOL_AT(sharedScrollXState, 0x80145ec6);
WEAK_SYMBOL_AT(sharedPositionYState, 0x80145ec8);
WEAK_SYMBOL_AT(sharedScrollYState, 0x80145eca);
WEAK_SYMBOL_AT(D_80146258, 0x80146258);
WEAK_SYMBOL_AT(D_8014625A, 0x8014625a);
WEAK_SYMBOL_AT(scenarioState, 0x80146870);
WEAK_SYMBOL_AT(sharedFrontFlagState, 0x80146871);
WEAK_SYMBOL_AT(areaStatusCode, 0x801490a8);
WEAK_SYMBOL_AT(areaMode, 0x801490c7);
WEAK_SYMBOL_AT(D_801492D8, 0x801492d8);
WEAK_SYMBOL_AT(stampMapBase, 0x8014931c);
WEAK_SYMBOL_AT(renderCellXState, 0x8014930a);
WEAK_SYMBOL_AT(renderCellYState, 0x8014930e);
WEAK_SYMBOL_AT(spriteMetricTable, 0x801f513c);
WEAK_SYMBOL_AT(drawEncodedTextAt, 0x8014f800);
WEAK_SYMBOL_AT(advanceFrontWorkSequence, 0x8014D978);

/* Local record tables: extern-array bindings so `as` expands the indexed
 * relocation with the original `addu $at,$at,$idx` operand order. */
WEAK_SYMBOL_AT(entryAvailabilityTable, 0x80144fe4);
WEAK_SYMBOL_AT(itemNameStrings, 0x801490d8);
WEAK_SYMBOL_AT(itemNameTerminator, 0x801490e4);
WEAK_SYMBOL_AT(seedResourceTable, 0x801f4d7c);
WEAK_SYMBOL_AT(mapCellOffsetTable, 0x801f4da0);
WEAK_SYMBOL_AT(cameraDrawSteps, 0x801f4fc4);
WEAK_SYMBOL_AT(entryKindMatchTable, 0x801f50e4);
WEAK_SYMBOL_AT(entryCodeStrings, 0x801f50e5);
WEAK_SYMBOL_AT(stateResolvedAnimMatches, 0x801f50f4);
WEAK_SYMBOL_AT(advanceCounter, 0x801f5194);
WEAK_SYMBOL_AT(partyOffsetPairTable, 0x801f51b8);
WEAK_SYMBOL_AT(workSequencePairTable, 0x801f51c8);
WEAK_SYMBOL_AT(panelUOriginTable, 0x801f51d8);
WEAK_SYMBOL_AT(panelVOriginTable, 0x801f51dc);
WEAK_SYMBOL_AT(panelTileSizeTable, 0x801f51e0);
WEAK_SYMBOL_AT(scratchpadVectors, 0x1f800014);

/* Local handler tables: extern-array bindings so `as` expands the
 * indexed relocation with the original `addu $at,$at,$idx` operand order. */
WEAK_SYMBOL_AT(scratchModeHandlerTable, 0x801f5100);
WEAK_SYMBOL_AT(publishWorkBaseSeed, 0x801f5114);
WEAK_SYMBOL_AT(stateStepHandlerTable, 0x801f511c);
WEAK_SYMBOL_AT(callWorkStepTable3, 0x801f512c);
WEAK_SYMBOL_AT(scratchModeSelectTable, 0x801f51ac);
WEAK_SYMBOL_AT(gridModeHandlerTable, 0x801f51d0);
