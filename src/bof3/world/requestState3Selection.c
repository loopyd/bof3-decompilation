#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 mode-3 handler selected by the overlay's handler pointer
 * table: while the shared selection gate byte selectionCount holds 3, it
 * requests state 3 from the target-local state helper stateRequestedSelectedModes and
 * advances byte 3 of the scratch work-record cursor at 0x1F800044; the shared
 * helper advanceFrontWorkSequence is called unconditionally afterwards and neither result
 * is used here.
 * @source 0x801DC514
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestState3Selection(void) {
  if (selectionCount == 3) {
    stateRequestedSelectedModes(3);
    scratchpadWorkPointer[3]++;
  }
  advanceFrontWorkSequence();
}
