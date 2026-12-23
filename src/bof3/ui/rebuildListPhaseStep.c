#include "bof3/ui/shop00_internal.h"

/* @source 0x801DF9B4
 * @behavior calls rebuildShopListState (shop list/state rebuild), then advances the
 *           UI phase byte D_80148651 and clears the overlay-local byte
 *           listRebuildFlagState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void rebuildListPhaseStep(void) {
  rebuildShopListState();
  /* The original increments the phase byte through a non-volatile, register-held
   * address: its store is scheduled past the epilogue `lw ra`, where a volatile
   * access stays pinned ahead of it (sibling shape:
   * queueScriptRecord0AdvanceRoot). */
  PSX_REF(u8, (u32)&D_80148651) += 1;
  listRebuildFlagState = 0;
}
