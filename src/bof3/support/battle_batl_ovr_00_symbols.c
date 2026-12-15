#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateRequestFrontendMode, 0x801eec40);
WEAK_SYMBOL_AT(stateGreyOutPalettes, 0x801eef10);
WEAK_SYMBOL_AT(renderPanelResetWork, 0x801ef0a8);
WEAK_SYMBOL_AT(emitTintedPanelBorder, 0x801ef180);
WEAK_SYMBOL_AT(renderFullscreenColorTile, 0x801ef318);
WEAK_SYMBOL_AT(setupLocalWorkRecords, 0x801eec7c);
