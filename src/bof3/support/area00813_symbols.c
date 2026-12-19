#include "bof3/world/area00813_internal.h"

/* Absolute bindings are grouped in the adjacent symbols/*.c translation units. */
WEAK_SYMBOL_AT(g_areaWork, 0x1f800044);

/* Shared PsyQ primitive cursor (owned by the main exe; weak-bound here so the
 * overlay resolves to the exe's definition at link time). */
WEAK_SYMBOL_AT(g_PrimCursor, 0x8014598c);
WEAK_SYMBOL_AT(countdownReadyFlagState, 0x8014601a);
WEAK_SYMBOL_AT(countdownSelectModeState, 0x80146028);
WEAK_SYMBOL_AT(scenarioWindowState, 0x80146865);
WEAK_SYMBOL_AT(workRecordCursorState, 0x80146884);
WEAK_SYMBOL_AT(workRecordTable, 0x80146888);
WEAK_SYMBOL_AT(recordTable, 0x80143fc8);
WEAK_SYMBOL_AT(scratchpadTypeFlagsTable, 0x1f800000);
WEAK_SYMBOL_AT(countdown, 0x801f53f4);
WEAK_SYMBOL_AT(areaStatusCode, 0x801490a8);
WEAK_SYMBOL_AT(areaMode, 0x801490c7);
WEAK_SYMBOL_AT(itemNameStrings, 0x801490d8);
WEAK_SYMBOL_AT(renderRadialCellsArgument, 0x801f53f0);
WEAK_SYMBOL_AT(stateReadyCountdownTable, 0x801f4674);
WEAK_SYMBOL_AT(resourceCountdownTable, 0x801f4680);
WEAK_SYMBOL_AT(dispatchScratchMode, 0x801f2c14);

/* Local handler table: extern-array binding so `as` expands the indexed
 * relocation with the original `addu $at,$at,$idx` operand order. */
WEAK_SYMBOL_AT(modeHandlerTable, 0x801f4688);
WEAK_SYMBOL_AT(areaModeHandlerTable, 0x801f46b0);
WEAK_SYMBOL_AT(statusCountdownHandlers, 0x801f46ec);
