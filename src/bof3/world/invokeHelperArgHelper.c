#include "bof3/bof3.h"

void renderScratchLevelTile(s32 arg0);
void publishRecordsOtRun(
    void);

/* @source 0x801F2D20
 * @behavior Thin overlay wrapper calling the helper at 0x801F2DF4 with the
 * constant argument 2 and then the helper at 0x801F2ED8 with no arguments;
 * takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void invokeHelperArgHelper(void) {
  renderScratchLevelTile(2);
  publishRecordsOtRun();
}
