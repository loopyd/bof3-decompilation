#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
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
/* Shared main-RAM decision halfword whose bit 1 gates sub-state 0. */
extern u16 D_801490A4;

void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */

/* @source 0x801F96E0
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's thirty-two-word primary-state handler table at 0x801FD5E8): it
 * switches on the shared sub-state byte D_80146875 over five cases through the
 * overlay-local jump table at 0x801F6DCC (payload offset 0x1CC). In sub-state
 * 0, once bit 1 of the shared decision halfword D_801490A4 is set, it masks the
 * shared front-end byte D_80145024 with 0x7F and starts audio action 0x23 when
 * that value is 1 or 0x24 when it is 2 through startFrontendAction; any other value
 * abandons the case, and the recognised one latches the shared phase byte
 * D_80143BB0 to 2 and advances the sub-state to 1. In sub-state 1, when
 * g_ScenarioProgress reads 2 while D_80143BB0 no longer reads 2 it advances the
 * sub-state to 2, and when g_ScenarioProgress instead reads 0xA it advances the
 * sub-state to 4. In sub-state 2 it starts audio action 0x25, latches
 * D_80143BB0 to 2 and advances the sub-state to 3. In sub-state 3, once
 * D_80143BB0 no longer reads 2, it runs the shared overlay release helper
 * releaseFrontendOverlay, clears g_ScenarioProgress, scenarioWindowState, D_80146866, D_80146867,
 * the sub-state byte and the shared primary state byte D_80146874. In sub-state
 * 4, once g_ScenarioProgress reads 0x14, it sets bit 0x1A of the shared flag
 * word D_8014686C, runs the same release tail and clears the same six bytes.
 * Every other sub-state value leaves the state untouched. It takes no arguments
 * and returns nothing; the 0x18-byte frame only keeps $ra and $s0, and the
 * common release tail after the two arms is shared by the original code. Its
 * 444 bytes were written from the switch-and-release statement shape of the
 * exact siblings audioStartAction5Phase (0x801F8430) and
 * stateSelectorContextBank (0x801F841C), with this span's own jump-table case
 * set, audio ids 0x23/0x24/0x25, mode mask 0x7F, progress tests 2/0xA/0x14 and
 * flag bit 0x1A read from its bytes. The mode dispatch is an inner two-case
 * `switch (D_80145024 & 0x7F)` whose default returns, which is what the
 * original's two `beq` arms converging on one shared call and its `j` to the
 * epilogue encode; reading D_80145024 once into a local and chaining two
 * `if`/`else if` tests instead measured 99 instructions at 396 bytes against
 * the original 111 at 444, with a different dispatch and release tail. The
 * sub-state 4 arm reads and writes g_ScenarioProgress through a local pointer,
 * which is what keeps its address in $s0 across the two calls. The name records
 * the evidenced action-0x23
 * start that opens the handler, matching the audioStartActionN Phase naming of
 * the exact siblings that open through startFrontendAction.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioStartAction23Phase(void) {
  switch (D_80146875) {
  case 0:
    if ((D_801490A4 & 2) != 0) {
      switch (D_80145024 & 0x7F) {
      case 1:
        startFrontendAction(0x23);
        break;
      case 2:
        startFrontendAction(0x24);
        break;
      default:
        return;
      }
      D_80143BB0 = 2;
      D_80146875 = 1;
    }
    break;
  case 1:
    if (g_ScenarioProgress == 2) {
      if (D_80143BB0 != 2) {
        D_80146875 = 2;
      }
    } else if (g_ScenarioProgress == 0xA) {
      D_80146875 = 4;
    }
    break;
  case 2:
    startFrontendAction(0x25);
    D_80143BB0 = 2;
    D_80146875 = 3;
    break;
  case 3:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 4: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 0x14) {
      setSharedFlagBit(D_8014686C, 0x1A);
      releaseFrontendOverlay();
      *progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  }
}
