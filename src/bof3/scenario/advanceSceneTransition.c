#include "bof3/bof3.h"
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC @kind function */

extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 D_80143BB0;
extern u8 D_80146874;
extern u8 D_80146875;
extern u32 D_8014686C;
extern u8 g_ScenarioProgress;
extern u8 D_8014832E;
extern s32 renderPairXState;
extern s32 D_8014930C;

void startFrontendAction(s32 action_id);
void func_80153DE8(void);
void releaseFrontendOverlay(void);
void setSharedFlagBit(u32 arg0, s32 arg1);

/* @source 0x801FAA70
 * @behavior Primary-state handler entry 1 of the nine-entry handler run at
 * 0x801FDE1C, which callPrimaryStateHandler2 indexes with the shared primary
 * state byte D_80146874. It switches the shared sub-state byte D_80146875 over
 * four cases: state 0, while the shared halfword frontModeGateState reads zero, queues
 * front-end action 1 through startFrontendAction, latches D_80143BB0 to 2 and
 * advances the sub-state to 1; state 1, while D_80143BB0 does not read 2, calls
 * setFrontLocalMode(1), stores 0x2D8000 and 0x5D0000 into the shared words
 * 0x80149308 and 0x8014930C, calls func_80153DE8, sets D_8014832E to 0x1F and
 * advances to 2; state 2, while frontModeGateState reads zero, sets g_ScenarioProgress
 * to 1 and advances to 3; and state 3, at progress byte 0x15, calls
 * releaseFrontendOverlay, clears scenario flag bit 0 of D_8014686C through setSharedFlagBit
 * and resets g_ScenarioProgress, D_80146874 and D_80146875 to zero. Every other
 * value returns without changes; it takes no arguments, returns nothing and its
 * 0x20-byte frame keeps $ra, $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceSceneTransition(void) {
  u8* state;
  u8* progress;

  state = &D_80146875;
  switch (*state) {
    case 0:
      if (frontModeGateState != 0) {
        break;
      }
      startFrontendAction(1);
      D_80143BB0 = 2;
      *state = 1;
      break;

    case 1:
      if (D_80143BB0 == 2) {
        break;
      }
      setFrontLocalMode(1);
      renderPairXState = 0x2D8000;
      D_8014930C = 0x5D0000;
      func_80153DE8();
      D_8014832E = 0x1F;
      *state = 2;
      break;

    case 2:
      if (frontModeGateState != 0) {
        break;
      }
      g_ScenarioProgress = 1;
      *state = 3;
      break;

    case 3:
      progress = &g_ScenarioProgress;
      if (*progress != 0x15) {
        break;
      }
      releaseFrontendOverlay();
      setSharedFlagBit(D_8014686C, 0);
      *progress = 0;
      D_80146874 = 0;
      *state = 0;
      break;
  }
}
