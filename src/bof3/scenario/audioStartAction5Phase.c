#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x80146867 @kind data */
extern u8 D_80146867;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;

void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);

/* @source 0x801F8430
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's thirty-two-word primary-state handler table at 0x801FD5E8): it
 * switches on the shared sub-state byte D_80146875. In sub-state 0 it starts
 * audio action 5 through startFrontendAction(5), latches the shared front-end phase
 * byte D_80143BB0 to 2 and advances the sub-state to 1. In sub-state 1, once
 * D_80143BB0 reads anything other than 2, it sets the shared main-RAM byte
 * D_80146866 to 1, advances the sub-state to 2, sets bit 0 of the shared flag
 * word D_8014686C through setSharedFlagBit and requests the shared selector
 * context bundle resolveFrontSelection(0x44, 0x1D0000, 0x1E0000, 0x80). In sub-state 2,
 * once g_ScenarioProgress reads 0x2D, it sets bit 1 of the flag word, runs the
 * shared overlay release helper releaseFrontendOverlay, clears scenarioWindowState, D_80146866,
 * D_80146867, the sub-state byte D_80146875 and the shared primary state byte
 * D_80146874. Every other sub-state value leaves the state untouched. It takes
 * no arguments and returns nothing; the 0x18-byte frame keeps $ra and $s0, and
 * $s0 holds the address of D_80146875 across the switch so the load and every
 * store of that byte use it. Its 292 bytes take the `u8 *state = &D_80146875`
 * switch spelling of the exact siblings stateSelectorContextBank (0x801F841C)
 * and audioStartAction84Phase (0x801FC2F0), with this span's own action id 5,
 * flag bit 0, context 0x44 bundle, progress 0x2D and D_80146866 publication
 * read from its own bytes. The name records the evidenced action-5 start that
 * opens the handler, matching the audioStartActionN Phase naming of the exact
 * siblings that open through startFrontendAction.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioStartAction5Phase(void) {
  u8* state = &D_80146875;

  switch (*state) {
  case 0:
    startFrontendAction(5);
    D_80143BB0 = 2;
    *state = 1;
    break;
  case 1:
    if (D_80143BB0 != 2) {
      D_80146866 = 1;
      *state = 2;
      setSharedFlagBit(D_8014686C, 0);
      resolveFrontSelection(0x44, 0x1D0000, 0x1E0000, 0x80);
    }
    break;
  case 2:
    if (g_ScenarioProgress == 0x2D) {
      setSharedFlagBit(D_8014686C, 1);
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      *state = 0;
      D_80146874 = 0;
    }
    break;
  }
}
