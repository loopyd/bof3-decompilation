#include "bof3/scenario/scena16_internal.h"

/* SLUS addresses called by this independently loaded overlay. */
WEAK_SYMBOL_AT(game_stop_selection_fx, 0x8015d404);
WEAK_SYMBOL_AT(game_queue_frontend_cue, 0x8015df18);
WEAK_SYMBOL_AT(yieldCallbackSlotScheduler, 0x8014b87c);

/* Main-RAM globals owned by the loaded image. */
WEAK_SYMBOL_AT(sharedPositionXState, 0x80145ec4);
WEAK_SYMBOL_AT(sharedPositionYState, 0x80145ec8);
WEAK_SYMBOL_AT(renderPairXState, 0x80149308);
WEAK_SYMBOL_AT(g_ScenarioProgress, 0x80146864);
WEAK_SYMBOL_AT(D_8014832E, 0x8014832e);
WEAK_SYMBOL_AT(primaryStateTable, 0x801f854c);
WEAK_SYMBOL_AT(secondaryStateTable, 0x801f8558);
WEAK_SYMBOL_AT(recordCallbackTable, 0x801f856c);
WEAK_SYMBOL_AT(D_80181EBA, 0x80181eba);
