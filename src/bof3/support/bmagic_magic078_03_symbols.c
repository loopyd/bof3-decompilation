#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(callDrawModeDispatch, 0x801eec04);
WEAK_SYMBOL_AT(renderPhasedRecordStage, 0x801eef28);
WEAK_SYMBOL_AT(renderWorkObjectMesh, 0x801ef318);
WEAK_SYMBOL_AT(renderPhasedWorkMatrix, 0x801efeb8);

/* Calls through the work step table between two mode-dependent sequences. */
WEAK_SYMBOL_AT(dispatchBetweenModeCalls, 0x801eff84);
WEAK_SYMBOL_AT(advanceOnLinkedTest, 0x801f0230);
