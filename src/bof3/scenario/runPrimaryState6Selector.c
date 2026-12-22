#include "bof3/bof3.h"

/* Shared scenario progress byte of the main executable: most waiting arms of
 * this body compare it against a constant, three arms store a constant in it
 * and two advance it by one. */
extern u8 g_ScenarioProgress;
/* Shared scenario flag word of the main executable, passed whole to the shared
 * flag-bit setter. */
extern u32 D_8014686C;
/* Shared gate halfword of the main executable: sub-states 1, 8 and 11 wait for
 * it to read zero. */
extern u16 frontModeGateState; /* @source 0x80143C40 */
/* Shared front-end mode byte of the main executable: mode 2 is busy, stops
 * sub-states 0, 5, 14 and 17 from acting, and sub-states 4 and 13 wait for it. */
extern u8 D_80143BB0;
/* Shared front-end selector halfword of the main executable: sub-states 4 and
 * 13 watch it for 0x0C and 0x11. */
extern u16 D_801490A8;
/* Shared mode halfword of the main executable: sub-states 5, 12 and 14 clear
 * its 0x100 bit and sub-state 12 raises its 0x80 bit. */
extern u16 D_80146258;
/* Shared event halfword sub-state 28 parks at 3 so the shared event chain picks
 * it up. */
extern u8 frontSideRouteState;
extern u8 scenarioWindowState; /* @source 0x80146865 */
extern u8 D_80146874;
extern u8 D_80146875;
/* Shared flag byte sub-state 2 raises bit 0 of and sub-state 10 clears it. */
extern u8 sharedFrontFlagState; /* @source 0x80146871 */
/* Shared halfword countdown sub-states 1, 2, 6, 8, 9, 19, 20, 21, 23, 24, 26
 * and 27 arm and tick. */
extern u16 frontStepCountdownState;
/* Shared effect bank byte and the two tint channel bytes the sequence arms
 * seed. */
extern u8 D_8014832E;
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
/* Shared effect pair the sequence arms arm and sub-state 28 reloads. */
extern s32 renderPairXState; /* @source 0x80149308 */
extern s32 D_8014930C;
/* Shared mode-index byte the cue arms hand to the shared cue helper. */
extern u8 frontSelectionState; /* @source 0x80145029 */

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
    u32 context_b, u8 context_kind);
/* Shared cue-and-mode helpers the sequence arms run. */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void func_80153DE8(void);
void func_80157F98(void);
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void queueFrontendCue(s32 arg0); /* @source 0x8015DF18 */
void func_801636A0(s32 arg0, s32 arg1);
s32 func_80163EA0(void);
void func_801BE1B0(u32 arg0);
void func_801C16B8(void);

/* @source 0x801FABA8
 * @behavior Word 6 (the word stored at 0x801FCFF8) of the nine-word primary
 * state handler table at 0x801FCFE0 that dispatchPrimaryStateHandler
 * (0x801F92F4) indexes with the signed shared primary state byte D_80146874
 * and invokes with no arguments, so no in-image jal targets this address and
 * that table word is its only reference in this payload. It switches on the
 * shared sub-state byte D_80146875 through the twenty-nine-entry absolute jump
 * table jtbl_801F6D6C_main at 0x801F6D6C in this payload leading table data,
 * bounded by sltiu against 0x1D, and any other value returns without a store.
 * Every shared cell is written through its own canonical label, so the
 * original re-forms the shared base for each store and no local pointer
 * survives across a call.
 * Sub-state 0, while the mode byte D_80143BB0 reads anything but 2, clears the
 * progress byte g_ScenarioProgress, selects local mode 0 through
 * setFrontLocalMode and advances to 1. Sub-state 1, once the gate halfword
 * frontModeGateState reads zero, arms the countdown frontStepCountdownState with 0x3C, clears the
 * effect bank byte D_8014832E and advances to 2. Sub-state 2 ticks that
 * countdown and once it reads zero requests selector context seed 0x63 with the
 * context words 0x60000 and 0x260000 and kind 0x80 through
 * resolveFrontSelection, advances to 3 and raises bit 0 of sharedFrontFlagState.
 * Sub-state 3 waits for progress 0xA, runs releaseFrontendOverlay and resets the primary
 * state byte and the sub-state byte to 0. Sub-state 4, while the mode byte reads
 * 2, waits for the selector halfword D_801490A8 to read 0x0C and then advances
 * to 5. Sub-state 5, while the mode byte reads anything but 2, clears the shared
 * byte scenarioWindowState, resets the primary state and sub-state bytes and clears bit
 * 0x100 of D_80146258. Sub-state 6 ticks the countdown and once it reads zero
 * arms the effect bank byte with 0x1F, stores 1 in the progress byte, selects
 * local mode 1 and advances to 7. Sub-state 7 waits for progress 5, selects
 * local mode 0 and advances to 8. Sub-state 8, once the gate halfword clears,
 * arms the countdown with 0x3C, clears the effect bank byte and advances to 9.
 * Sub-state 9 ticks the countdown and once it reads zero runs
 * triggerFrontendSelectionCue(frontSelectionState, 0x64, 8), func_801636A0(0, 1) and func_801C16B8 and
 * advances to 0xA. Sub-state 10, once the predicate func_80163EA0 answers a
 * nonzero low byte, arms the effect bank byte with 0x1F, clears bit 0 of
 * sharedFrontFlagState, runs func_80157F98 and setFrontLocalMode(1) and advances to 0xB.
 * Sub-state 11, once the gate halfword clears, stores 6 in the progress byte and
 * advances to 0xC. Sub-state 12 waits for progress 8, raises bit 0x80 of
 * D_80146258, runs releaseFrontendOverlay, clears the progress byte, the primary state
 * byte and the sub-state byte. Sub-state 13, while the mode byte reads 2,
 * waits for the selector halfword to read 0x11 and then advances to 0xE.
 * Sub-state 14, while the mode byte reads anything but 2, resets the primary
 * state and sub-state bytes and clears bit 0x100 of D_80146258. Sub-state 15
 * runs func_801BE1B0(2) and advances to 0x10. Sub-state 16 waits for progress 1,
 * clears the effect bank byte and advances to 0x11. Sub-state 17 requests
 * selector context seed 0x63 with the context words 0x68000 and 0x230000 and
 * kind 0x83 through resolveFrontSelection, stores 0xFF in both tint channel
 * bytes frontRequestKindState and pendingEntryModeState and advances to 0x12. Sub-state 18 arms the
 * effect bank byte with 0x1F, arms the countdown with 0x3C and advances to
 * 0x13. Sub-state 19, while the countdown is zero, clears the effect bank byte
 * and advances to 0x14; otherwise it runs queueFrontendCue(0x201) when the
 * countdown reads 0x32 and again when it reads 0xA, then decrements it.
 * Sub-state 20 stores 0x58000 and 0xB8000 in renderPairXState and D_8014930C, runs
 * func_80153DE8, arms the countdown with 0xA and advances to 0x15. Sub-state 21
 * ticks the countdown and once it reads zero arms the effect bank byte with
 * 0x1F, advances the progress byte and the sub-state byte to 0x16. Sub-state 22
 * waits for progress 4, clears the effect bank byte and advances to 0x17.
 * Sub-state 23 stores 0x68000 and 0x230000 in renderPairXState and D_8014930C, runs
 * func_80153DE8, arms the countdown with 0xA and advances to 0x18. Sub-state 24
 * ticks the countdown and once it reads zero arms the effect bank byte with
 * 0x1F, advances the progress byte and the sub-state byte to 0x19. Sub-state 25
 * waits for progress 9, clears the effect bank byte and advances to 0x1A.
 * Sub-state 26 stores 0x60000 and 0x90000 in renderPairXState and D_8014930C, runs
 * func_80153DE8 and advances to 0x1B. Sub-state 27 ticks the countdown and once
 * it reads zero arms the effect bank byte with 0x1F, advances the progress byte
 * and the sub-state byte to 0x1C. Sub-state 28 waits for progress 0xD, runs
 * releaseFrontendOverlay, stores 3 in the shared event halfword frontSideRouteState, raises flag
 * bit 0x1C of D_8014686C and resets the primary state and sub-state bytes.
 * It takes no arguments and returns nothing; its 0x18-byte frame keeps $ra and
 * $s0 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState6Selector(void) {
  switch (D_80146875) {
  case 0:
    if (D_80143BB0 == 2u) {
      break;
    }
    g_ScenarioProgress = 0;
    setFrontLocalMode(0);
    D_80146875 = 1;
    break;
  case 1:
    if (frontModeGateState != 0u) {
      break;
    }
    frontStepCountdownState = 0x3C;
    D_8014832E = 0;
    D_80146875 = 2;
    break;
  case 2: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    resolveFrontSelection(0x63, 0x60000, 0x260000, 0x80);
    D_80146875 = 3;
    sharedFrontFlagState = sharedFrontFlagState | 1;
    break;
  }
  case 3:
    if (g_ScenarioProgress != 0xAu) {
      break;
    }
    releaseFrontendOverlay();
    D_80146874 = 0;
    D_80146875 = 0;
    break;
  case 4:
    if (D_80143BB0 != 2u) {
      break;
    }
    if (D_801490A8 != 0xCu) {
      break;
    }
    D_80146875 = 5;
    break;
  case 5:
    if (D_80143BB0 != 2u) {
      scenarioWindowState = 0;
      D_80146874 = 0;
      D_80146875 = 0;
      D_80146258 = D_80146258 & 0xFEFF;
    }
    break;
  case 6: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    D_8014832E = 0x1F;
    g_ScenarioProgress = 1;
    setFrontLocalMode(1);
    D_80146875 = 7;
    break;
  }
  case 7:
    if (g_ScenarioProgress != 5u) {
      break;
    }
    setFrontLocalMode(0);
    D_80146875 = 8;
    break;
  case 8:
    if (frontModeGateState != 0u) {
      break;
    }
    frontStepCountdownState = 0x3C;
    D_8014832E = 0;
    D_80146875 = 9;
    break;
  case 9: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
    func_801636A0(0, 1);
    func_801C16B8();
    D_80146875 = 0xA;
    break;
  }
  case 10: {
    u8 *flag;

    if ((u8)func_80163EA0() == 0) {
      break;
    }
    D_8014832E = 0x1F;
    flag = &sharedFrontFlagState;
    *flag = *flag & 0xFE;
    func_80157F98();
    setFrontLocalMode(1);
    D_80146875 = 0xB;
    break;
  }
  case 11:
    if (frontModeGateState != 0u) {
      break;
    }
    g_ScenarioProgress = 6;
    D_80146875 = 0xC;
    break;
  case 12: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 8u) {
      break;
    }
    D_80146258 = D_80146258 | 0x80;
    releaseFrontendOverlay();
    *progress = 0;
    D_80146874 = 0;
    D_80146875 = 0;
    break;
  }
  case 13:
    if (D_80143BB0 != 2u) {
      break;
    }
    if (D_801490A8 != 0x11u) {
      break;
    }
    D_80146875 = 0xE;
    break;
  case 14:
    if (D_80143BB0 != 2u) {
      D_80146874 = 0;
      D_80146875 = 0;
      D_80146258 = D_80146258 & 0xFEFF;
    }
    break;
  case 15:
    func_801BE1B0(2);
    D_80146875 = 0x10;
    break;
  case 16:
    if (g_ScenarioProgress != 1u) {
      break;
    }
    D_8014832E = 0;
    D_80146875 = 0x11;
    break;
  case 17:
    resolveFrontSelection(0x63, 0x68000, 0x230000, 0x83);
    frontRequestKindState = 0xFF;
    pendingEntryModeState = 0xFF;
    D_80146875 = 0x12;
    break;
  case 18:
    D_8014832E = 0x1F;
    frontStepCountdownState = 0x3C;
    D_80146875 = 0x13;
    break;
  case 19: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      if (*countdown == 0x32u) {
        queueFrontendCue(0x201);
      }
      if (*countdown == 0xAu) {
        queueFrontendCue(0x201);
      }
      *countdown = *countdown - 1;
      break;
    }
    D_8014832E = 0;
    D_80146875 = 0x14;
    break;
  }
  case 20:
    renderPairXState = 0x58000;
    D_8014930C = 0xB8000;
    func_80153DE8();
    frontStepCountdownState = 0xA;
    D_80146875 = 0x15;
    break;
  case 21: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    {
      u8 *progress;
      u8 value;

      D_8014832E = 0x1F;
      progress = &g_ScenarioProgress;
      value = *progress + 1;
      D_80146875 = 0x16;
      *progress = value;
    }
    break;
  }
  case 22:
    if (g_ScenarioProgress != 4u) {
      break;
    }
    D_8014832E = 0;
    D_80146875 = 0x17;
    break;
  case 23:
    renderPairXState = 0x68000;
    D_8014930C = 0x230000;
    func_80153DE8();
    frontStepCountdownState = 0xA;
    D_80146875 = 0x18;
    break;
  case 24: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    {
      u8 *progress;
      u8 value;

      D_8014832E = 0x1F;
      progress = &g_ScenarioProgress;
      value = *progress + 1;
      D_80146875 = 0x19;
      *progress = value;
    }
    break;
  }
  case 25:
    if (g_ScenarioProgress != 9u) {
      break;
    }
    D_8014832E = 0;
    D_80146875 = 0x1A;
    break;
  case 26:
    renderPairXState = 0x60000;
    D_8014930C = 0x90000;
    func_80153DE8();
    D_80146875 = 0x1B;
    break;
  case 27: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    {
      u8 *progress;
      u8 value;

      D_8014832E = 0x1F;
      progress = &g_ScenarioProgress;
      value = *progress + 1;
      D_80146875 = 0x1C;
      *progress = value;
    }
    break;
  }
  case 28:
    if (g_ScenarioProgress != 0xDu) {
      break;
    }
    releaseFrontendOverlay();
    frontSideRouteState = 3;
    setSharedFlagBit(D_8014686C, 0x1C);
    D_80146874 = 0;
    D_80146875 = 0;
    break;
  }
}
