#include "bof3/world/area03004_internal.h"

/* The first store goes through the fixed-address scratch-cursor view, not the
 * named scratchpadWorkPointer symbol: only that form puts the stored constant in the bnez
 * delay slot (li v0,1 ahead of the folded cursor load), the lever recorded by
 * siblings publishPanelTemplateSelect and
 * renderPanelPadGate in this target. */

/* @source 0x801DC7EC
 * @behavior Initializes three scratch work-record bytes when the shared mode is zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeModeGateStep(void)
{
  if (frontModeGate == 0) {
    WORLD00_AREA030_SCRATCH_PTR[2] = 1;
    scratchpadWorkPointer[3] = 0;
    scratchpadWorkPointer[4] = 0;
  }
}
