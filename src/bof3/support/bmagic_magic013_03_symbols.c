#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(setupResetRecordFlags, 0x801eed28);
WEAK_SYMBOL_AT(stateSpawnSelectedSlot, 0x801eeea0);
WEAK_SYMBOL_AT(stateSeedRecordPosition, 0x801ef0a4);
WEAK_SYMBOL_AT(stateCountdownSpawnRecords, 0x801ef1f0);
WEAK_SYMBOL_AT(stateReflectMotionRepeat, 0x801ef36c);
WEAK_SYMBOL_AT(stateWaitChildrenRelease, 0x801ef484);
WEAK_SYMBOL_AT(stateDriftFallRelease, 0x801eff88);
WEAK_SYMBOL_AT(renderFlatTriangleTint, 0x801f0164);
WEAK_SYMBOL_AT(dispatchSubstepRender, 0x801ef014);
WEAK_SYMBOL_AT(projectInstallMirroredTransform, 0x801ef648);
WEAK_SYMBOL_AT(renderRadialMirroredQuads, 0x801ef79c);
