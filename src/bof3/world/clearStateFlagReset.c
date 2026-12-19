#include "bof3/world/area00813_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

extern void selectActiveWorkSequence(u32 flag);

/* @source 0x801F31D0
 * @behavior installs the local area state as both the current state and the
 *           scratchpad state, requests resource 1 through the shared area
 *           resource selector, clears bit 0x40 in the current state byte at
 *           offset 0x118, restores the previous scratchpad state pointer and
 *           finally calls the shared 0x80196070 work-area reset helper.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearStateFlagReset(void) {
  volatile World00Area008State* previous;

  previous = g_areaWork;
  currentState = &areaState;
  g_areaWork = &areaState;
  selectActiveWorkSequence(1);
  currentState->unk_118 &= 0xBFu;
  g_areaWork = previous;
  stateClearWorkHead();
}
