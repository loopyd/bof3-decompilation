#include "bof3/world/area00813_internal.h"

#include <rand.h>

extern void selectActiveWorkSequence(u32 flag); /* @source 0x8014D6B8 */

/* @source 0x801F2E1C
 * @behavior mode-3 handler of the scratchpad mode dispatch table
 *           (modeHandlerTable entry 3, dispatched by dispatchMode): selects
 *           area mode 9 when the shared high-bit flag is set; selects
 *           mode 6 and restarts the shared secondary state bytes when the
 *           shared state byte 0x80146865 reads 1; otherwise decrements the
 *           shared countdown byte and, when the decremented value is below 2,
 *           clears the shared secondary state byte, installs the local area
 *           state as both the current state and the scratchpad state, requests
 *           the shared area resource selector with argument 1, stores the
 *           random countdown-table byte into the shared countdown, restores the
 *           previous scratchpad state pointer and selects mode 4 on it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCountdownResourceSelect(void) {
  volatile World00Area008State* previous;
  u8 remaining;

  if ((D_80146867 & 0x80u) != 0u) {
    g_areaWork->mode = 9;
    return;
  }

  if (scenarioWindowState == 1) {
    D_80146866 = 5;
    scenarioWindowState = 2;
    g_areaWork->mode = 6;
    return;
  }

  remaining = (u8)(countdown - 1u);
  countdown = remaining;
  if (remaining < 2u) {
    D_80146866 = 2;
    previous = g_areaWork;
    currentState = &areaState;
    g_areaWork = &areaState;
    selectActiveWorkSequence(1);
    countdown = resourceCountdownTable[rand() & 3];
    g_areaWork = previous;
    previous->mode = 4;
  }
}
