#include "bof3/world/area00813_internal.h"

extern void selectActiveWorkSequence(u32 flag);

/* @behavior Selects disabled mode when the shared high-bit flag is set;
 * otherwise installs and enables the area resource, then selects mode 2.
 * @source 0x801F2C88
 * @status exact
 * @match 100.00
 * @residual none
 */
void loadResourceSelect(void) {
  volatile World00Area008State* previous;

  if ((D_80146867 & 0x80u) != 0u) {
    g_areaWork->mode = 9;
    return;
  }

  previous = g_areaWork;
  currentState = &areaState;
  g_areaWork = &areaState;
  resourceInstalledFlagState |= 0x40;
  selectActiveWorkSequence(0x10);
  D_80146866 = 1;
  g_areaWork = previous;
  previous->mode = 2;
}
