#include "bof3/ui/game01_internal.h"

/* @behavior closes the current selection FX, restores layout bank `0`, installs
 * the alternate frontend callback loop, then exits the active EXE callback
 * thread.
 * @source 0x801D1000
 * @status exact
 * @match 100.00
 * @residual none
 */
void finalizeExit(void) {
  volatile u16* effect_busy;

  effect_busy = (volatile u16*)0x80140000u;
  if (effect_busy[0x1e20] != 0u) {
    return;
  }

  stopSelectionFx();
  resetLayoutBank(0u);
  installCallbackSlot(0, func_80196F78);
  func_8014B8B0();
}
