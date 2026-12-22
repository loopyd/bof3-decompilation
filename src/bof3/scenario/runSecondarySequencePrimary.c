#include "bof3/bof3.h"

/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;
/* @source 0x80146874 @kind unknown */
extern u8 D_80146874;
/* @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;
/* @source 0x80146876 @kind unknown */
extern u16 frontStepCountdownState;
/* @source 0x8014686C @kind unknown */
extern u32 D_8014686C;
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x80143C40 @kind unknown */
extern u16 frontModeGateState;
/* @source 0x8014832E @kind unknown */
extern u8 D_8014832E;
/* @source 0x80149332 @kind unknown */
extern u8 viewGateState;

void setSharedFlagBit(u32 arg0, s32 arg1);
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void releaseFrontendOverlay(void);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
void func_801BE1B0(u32 arg0);
void func_801C601C(u32 arg0);

/* @source 0x801F7A44
 * @behavior Primary state 1 of this overlay, reached as word 1 of the
 *           eighteen-word overlay handler table at 0x801FE3E4 that
 *           dispatchPrimaryStateTable indexes with
 *           the shared primary scene state byte D_80146874. It steps the shared
 *           secondary scene state byte D_80146875 through an eleven-entry case
 *           table, and every value of that byte above 0x0A falls to the
 *           epilogue. State 0, unless the shared front-end phase byte
 *           D_80143BB0 reads 2, raises the shared front-end progress byte
 *           g_ScenarioProgress to 1, runs the GAME.EMI helper func_801BE1B0
 *           with mode 0 and arms secondary state 1; state 1, at progress 8,
 *           arms secondary state 2, hands the scenario flag word D_8014686C and
 *           mode 0x3E to setSharedFlagBit and runs resolveFrontSelection with
 *           0x27, 0x1E0000, 0x270000 and 0x82; state 2 runs func_801C601C with
 *           mode 1, hands the same flag word and mode 3 to setSharedFlagBit and
 *           arms secondary state 3; state 3, at progress 0x11, raises the
 *           progress byte to 0, arms secondary state 4, seeds the shared
 *           countdown halfword frontStepCountdownState with 0xB4, clears D_8014832E and runs
 *           resolveFrontSelection with 0x27, 0x598000, 0x100000 and 0x82; state 4
 *           decrements that countdown on every call and, once the value it read
 *           was already 0, runs setFrontLocalMode with mode 5, writes 0x1F into
 *           D_8014832E and arms secondary state 7; state 7, while the shared
 *           halfword frontModeGateState reads 0, raises the progress byte to 1 and arms
 *           secondary state 0x0A; state 0x0A, at progress 2 with viewGateState
 *           clear, hands the flag word and mode 0x3E to clearSharedFlagBit, hands it
 *           mode 3 to setSharedFlagBit, runs the release helper releaseFrontendOverlay and
 *           clears the progress byte and both state bytes. States 5, 6, 8 and 9
 *           have no body. The 0x18-byte frame keeps $ra and $s0 across the
 *           calls, the state-byte load and its bound test are hoisted above the
 *           frame setup, and the eleven-entry case table sits in the overlay
 *           rodata slot at 0x801F6C3C.
 *           Representation note: states 3 and 0x0A read and clear the same
 *           progress byte around a call, so both take a local pointer to it, and
 *           state 4 addresses the countdown halfword through a local pointer so
 *           one base register serves its load and its store; the first seed
 *           spelled all three as plain globals with no rodata placement and
 *           measured 114 of 138 instructions at 556 bytes, while this pointer
 *           spelling with the eleven-entry table placed at 0x801F6C3C measured
 *           138 of 138 at 552 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSecondarySequencePrimary(
    void) {
  switch (D_80146875) {
    case 0:
      if (D_80143BB0 == 2u) {
        break;
      }

      g_ScenarioProgress = 1u;
      func_801BE1B0(0);
      D_80146875 = 1u;
      break;

    case 1:
      if (g_ScenarioProgress != 8u) {
        break;
      }

      D_80146875 = 2u;
      setSharedFlagBit(D_8014686C, 0x3E);
      resolveFrontSelection(0x27u, 0x1E0000, 0x270000, 0x81u);
      break;

    case 2:
      func_801C601C(1u);
      setSharedFlagBit(D_8014686C, 3);
      D_80146875 = 3u;
      break;

    case 3: {
      u8* progress = &g_ScenarioProgress;

      if (*progress != 0x11u) {
        break;
      }

      *progress = 0u;
      D_80146875 = 4u;
      frontStepCountdownState = 0xB4;
      D_8014832E = 0u;
      resolveFrontSelection(0x27u, 0x598000, 0x100000, 0x82u);
      break;
    }

    case 4: {
      u16* counter = &frontStepCountdownState;
      u16 remaining = *counter;

      *counter = remaining - 1;
      if (remaining != 0) {
        break;
      }

      setFrontLocalMode(5u);
      D_8014832E = 0x1F;
      D_80146875 = 7u;
      break;
    }

    case 7:
      if (frontModeGateState != 0) {
        break;
      }

      g_ScenarioProgress = 1u;
      D_80146875 = 0xAu;
      break;

    case 10: {
      u8* progress = &g_ScenarioProgress;

      if (*progress != 2u) {
        break;
      }
      if (viewGateState != 0) {
        break;
      }

      clearSharedFlagBit(D_8014686C, 0x3E);
      setSharedFlagBit(D_8014686C, 3);
      releaseFrontendOverlay();
      *progress = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      break;
    }
  }
}
