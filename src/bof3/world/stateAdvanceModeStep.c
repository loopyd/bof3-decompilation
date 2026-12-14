#include "bof3/world/area03004_internal.h"

/* @behavior increments scratch byte 0x03 when the shared state byte is 6.
 * @source 0x801D9E08
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceModeStep(void) {
  u8* scratch;

  if (selectionMode == 6) {
    scratch = WORLD00_AREA030_SCRATCH_PTR;
    scratch[3]++;
  }
}
