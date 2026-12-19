#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801DDE94
 * @behavior Stores the requested state and advances selected shared modes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRequestedSelectedModes(s32 state)
{
  u8* modePtr;
  s32 savedState;
  u8 mode;

  savedState = state;
  mode = selectionMode;
  if ((mode == 4) || (mode == 6) || (mode == 0)) {
    modePtr = &selectionMode;
    modeAdvanceFlagState = 1;
    *modePtr = *modePtr + 1;
  }
  requestedModeState = savedState;
}
