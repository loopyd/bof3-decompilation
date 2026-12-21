#include "bof3/bof3.h"

extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 D_80143F1F;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 D_80146258;
extern u32 D_8014686C;
extern u8 g_ScenarioProgress;

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);

/* @source 0x801FC1C4
 * @behavior Primary-state handler entry 5 of the nine-entry handler run at
 * 0x801FDE1C, which callPrimaryStateHandler2 indexes with D_80146874. It
 * switches the shared sub-state byte D_80146875 over three cases: state 0 plays
 * resolveFrontSelection(0x35, 0x120000, 0x180000, 1), sets D_80143F1F to 0x4D and
 * advances to 1; state 1 advances to 2 while the shared halfword frontModeGateState
 * reads zero; state 2, at progress byte 9, clears scenario flag bit 7 through
 * setSharedFlagBit(D_8014686C, 7), plays resolveFrontSelection(0x58, 0x350000, 0x230000,
 * 3), clears bit 0x08 of the shared halfword D_80146258, calls releaseFrontendOverlay and
 * clears D_80146874 and D_80146875. Other values return untouched; it takes no
 * arguments, returns nothing, and its 0x18-byte frame keeps $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueScenePlaybackCues(void) {
  u8* state;

  state = &D_80146875;
  switch (*state) {
    case 0:
      resolveFrontSelection(0x35, 0x120000, 0x180000, 1);
      D_80143F1F = 0x4D;
      *state = 1;
      break;

    case 1:
      if (frontModeGateState == 0) {
        *state = 2;
      }
      break;

    case 2:
      if (g_ScenarioProgress != 9) {
        break;
      }
      setSharedFlagBit(D_8014686C, 7);
      resolveFrontSelection(0x58, 0x350000, 0x230000, 3);
      D_80146258 &= 0xFFF7;
      releaseFrontendOverlay();
      D_80146874 = 0;
      *state = 0;
      break;
  }
}
