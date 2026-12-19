#include "bof3/world/area00813_internal.h"

#include <rand.h>

extern void selectActiveWorkSequence(u32 flag);

/* @source 0x801F30B8
 * @behavior selects area mode 9 when the shared high-bit flag is set;
 *           otherwise installs the local area state as both the current state
 *           and the scratchpad state and, when the shared area state halfword
 *           reads 8 while the shared state byte 0x8014601A reads 1, requests
 *           the shared area resource selector with argument 1, stores the
 *           random mode-table byte into the shared countdown, restores the
 *           previous scratchpad state pointer and selects mode 8 on it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armCountdownSelect(void) {
  volatile World00Area008State* previous;

  if ((D_80146867 & 0x80u) != 0u) {
    g_areaWork->mode = 9;
    return;
  }

  previous = g_areaWork;
  currentState = &areaState;
  g_areaWork = &areaState;

  if (countdownSelectModeState == 8) {
    if (countdownReadyFlagState == 1) {
      selectActiveWorkSequence(1);
      countdown = resourceCountdownTable[rand() & 3];
      g_areaWork = previous;
      previous->mode = 8;
    }
  }
}
