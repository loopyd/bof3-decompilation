#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DAFBC
 * @behavior When selectionCount is 3, call func_8015D404(0, 0) and activateFrontendSelection(0x29,
 * 100, 8), request state 2, advance D_8014420D, clear work byte 9 and advance
 * work byte 3. Always call the pair-sequence step advanceFrontWorkSequence afterwards.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceSelectionSequence(void) {
  u8* work;

  if (selectionCount == 3) {
    func_8015D404(0, 0);
    activateFrontendSelection(0x29, 100, 8);
    stateRequestedSelectedModes(2);
    D_8014420D++;
    work = scratchpadWorkPointer;
    work[9] = 0;
    work = scratchpadWorkPointer;
    work[3]++;
  }
  advanceFrontWorkSequence();
}
