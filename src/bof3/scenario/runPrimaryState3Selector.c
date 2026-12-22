#include "bof3/bof3.h"

/* Shared scenario progress byte of the main executable: most waiting arms of
 * this body compare it against a constant, sub-state 12 tests it as an
 * unsigned bound and two arms advance it by one. */
extern u8 g_ScenarioProgress;
/* Shared scenario flag word of the main executable, passed whole to the shared
 * flag-bit setter. */
extern u32 D_8014686C;
/* Shared gate halfword of the main executable: sub-states 0, 4, 20 and 23 wait
 * for it to read zero. */
extern u16 frontModeGateState; /* @source 0x80143C40 */
/* Shared front-end mode byte of the main executable: mode 2 is busy and stops
 * sub-states 1 and 22 from acting, and sub-states 0 and 21 park it at 2. */
extern u8 D_80143BB0;
/* Shared mode halfword of the main executable: sub-state 3 clears its 0x80 bit,
 * sub-state 9 raises it and sub-state 26 clears it. */
extern u16 D_80146258;
/* Shared front-end allocator answer byte: the claim arm publishes the index
 * findFreeRecord answers there and re-reads it for every record store, because a
 * store through the record table may alias the slot itself. */
extern u8 scratchpadTypeFlagsTable[]; /* @source 0x1F800000 @kind data */
extern u8 scenarioWindowState; /* @source 0x80146865 */
extern u8 D_80146874;
extern u8 D_80146875;
/* Shared halfword countdown sub-state 2 arms with 0x2D, sub-states 3, 4 and 21
 * tick and sub-state 20 arms with 0x78. */
extern u16 frontStepCountdownState;
/* Shared effect bank byte and the two tint channel bytes the sequence arms
 * seed. */
extern u8 D_8014832E;
extern u8 frontRequestKindState;
extern u8 D_80143F1F;
/* Shared coordinate halfword the claim arm copies into the seeded row. */
extern s16 D_801492DA;
/* Shared main-RAM player position pair sub-state 11 hands to the shared
 * geometry helper. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern s32 sharedPositionYState; /* @source 0x80145EC8 */
/* Shared trigger words sub-state 12 copies into the shared effect pair. */
extern s32 D_80146004;
extern s32 D_80146008;
/* Shared effect pair and halfword the sequence arms arm. */
extern s32 renderPairXState; /* @source 0x80149308 */
extern s32 D_8014930C;
extern u16 viewScaleState;
/* Shared completion flag byte sub-state 13 waits on. */
extern u8 viewGateState;
/* Shared mode-index byte the two cue arms hand to the shared cue helper. */
extern u8 frontSelectionState; /* @source 0x80145029 */

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses every field through its own
 * absolute symbol, because the original re-forms the base and adds the scaled
 * row offset for each access.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* Row byte 5, the entry handler selector seeded with 0x13 by the claim arm.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[];
/* Row byte 9, the entry state byte seeded with 0x80 by the claim arm.
 * @source 0x80143FD1 @kind unknown
 */
extern u8 frontEntryValueTable[];
/* Row word 0x64, the fourth word of the seeded row.
 * @source 0x8014402C @kind unknown
 */
extern u8 entryOriginXTable[];
/* Row word 0x68, the fifth word of the seeded row.
 * @source 0x80144030 @kind unknown
 */
extern u8 entryOriginYTable[];
/* Row word 0x6C, the sixth word of the seeded row.
 * @source 0x80144034 @kind unknown
 */
extern u8 entryOriginZTable[];

/* Front-end record allocator of the shared main-executable data segment: it
 * answers the index of the next free 0x74-byte row at 0x80143FC8, or 0xFF when
 * every row is occupied. Splat binds its address through this target's
 * generated undefined_funcs_auto.txt. */
u8 findFreeRecord(void); /* @source 0x8019601C */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
    u32 context_b, u8 context_kind);
/* Shared cue-and-mode helpers the sequence arms run. */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void startFrontendAction(u32 arg0); /* @source 0x80150224 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendSession(void); /* @source 0x8015C088 */
void queueFrontendCue(s32 arg0); /* @source 0x8015DF18 */
void func_80161D20(s32 arg0);
void func_801636A0(s32 arg0, s32 arg1);
s32 func_80163EA0(void);
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void func_801BE1B0(u32 arg0);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void func_801C16B8(void);
void func_801C601C(s32 arg0);
void func_801C7A54(s32 arg0);

/* @source 0x801F9880
 * @behavior Word 3 (the word stored at 0x801FCFF0) of the nine-word primary
 * state handler table at 0x801FCFE0 that dispatchPrimaryStateHandler
 * (0x801F92F4) indexes with the signed shared primary state byte D_80146874
 * and invokes with no arguments, so no in-image jal targets this address and
 * that table word is its only reference in this payload. It switches on the
 * shared sub-state byte D_80146875 through the fifty-one-entry absolute jump
 * table jtbl_801F6C24_main at 0x801F6C24 in this payload leading table data,
 * bounded by sltiu against 0x33, and every value without an arm returns
 * without a store. Every shared cell is written through its own canonical
 * label, so the original re-forms the shared base for each store and no local
 * pointer survives across a call.
 * Sub-state 0, once the gate halfword frontModeGateState reads zero, requests action 1
 * through startFrontendAction, parks the mode byte D_80143BB0 at 2 and advances to 1.
 * Sub-state 1, while the mode byte reads anything but 2, selects local mode 1
 * through setFrontLocalMode, arms the effect bank byte D_8014832E with 0x1F, runs
 * func_801BE1B0(0) and func_801C601C(0) and advances to 2. Sub-state 2 waits for
 * progress 0x22, clears the effect bank byte, runs queueFrontendCue(0x203), arms
 * the countdown frontStepCountdownState with 0x2D and advances to 3. Sub-state 3 ticks that
 * countdown and, once it reads zero, clears bit 0x80 of D_80146258, requests
 * selector context seed 0x29 with the context words 0x230000 and 0x2D0000 and
 * kind 5 through resolveFrontSelection, stores 0x31 in D_80143F1F and advances
 * to 4. Sub-state 4, once the gate halfword clears, ticks the countdown and
 * once it reads zero selects local mode 1, arms the effect bank byte with
 * 0x1F, stores 1 in the progress byte and advances to 5. Sub-state 5 waits for
 * progress 2, asks the shared allocator findFreeRecord for a front-end record
 * index, publishes it in scratchpad byte 0 and, unless the byte reads 0xFF,
 * seeds the 0x74-byte row it selects with byte 0 = 1, byte 5 = 0x13, word 0x64
 * = -0x2AA, word 0x68 = the shared coordinate halfword D_801492DA, word 0x6C =
 * 0x200 and byte 9 = 0x80, then advances to 0x32. Sub-state 50, once progress
 * reads 9, queues triggerFrontendSelectionCue(frontSelectionState, 0x64, 8) and activateFrontendSelection(0x55,
 * 0x64, 8) and advances to 6. Sub-state 6 waits for progress 0x18, raises flag
 * bit 4 of D_8014686C and advances to 7. Sub-state 7 waits for progress 0x25,
 * raises flag bit 3, clears the shared byte scenarioWindowState, runs func_801C16B8 and
 * releaseFrontendOverlay and advances to 8. Sub-state 8 waits for that byte to read
 * 0x15, raises flag bit 5 and advances to 9. Sub-state 9 waits for progress
 * 0x2B, raises bit 0x80 of D_80146258, raises flag bit 6 and resets the primary
 * state byte D_80146874 and the sub-state byte to 0. Sub-state 10 runs
 * startFrontendSession and func_801BE1B0(5) and advances to 0xB. Sub-state 11 waits for
 * progress 0x0F, hands the shared position pair sharedPositionXState/sharedPositionYState and 0x10
 * to func_801BFE34, runs func_801C7A54(0x10) and advances to 0xC. Sub-state 12
 * returns while progress is below 0x14; at 0x14 it arms viewScaleState with 0x20,
 * advances to 0xD and copies D_80146004 and D_80146008 into renderPairXState and
 * D_8014930C, otherwise it selects local mode 0 and parks the sub-state at
 * 0x14. Sub-state 13, while viewGateState reads zero, stores 0x15 in the progress
 * byte and advances to 0xE. Sub-state 14 waits for progress 0x1D, runs
 * func_80161D20(frontSelectionState) and func_801636A0(3, 1) and advances to 0xF.
 * Sub-state 15, once the predicate func_80163EA0 answers a nonzero low byte,
 * queues activateFrontendSelection(frontSelectionState, 0x64, 8), advances the progress byte and
 * the sub-state byte to 0x10. Sub-state 16 waits for progress 0x1F, stores
 * 0x58 in it and advances to 0x1A. Sub-state 20, once the gate halfword clears,
 * stores 0x5E0000 and 0x80000 in renderPairXState and D_8014930C, arms viewScaleState
 * with 0x20, arms the countdown with 0x78, clears the effect bank byte and
 * advances to 0x15. Sub-state 21 ticks the countdown and once it reads zero
 * requests action 0x32 through startFrontendAction, parks the mode byte at 2 and
 * advances to 0x16. Sub-state 22, while the mode byte reads anything but 2,
 * selects local mode 1, arms the effect bank byte with 0x1F, runs func_801C16B8,
 * stores 0x51 in the progress byte and advances to 0x17. Sub-state 23, once the
 * gate halfword clears, advances to 0x18. Sub-state 24 waits for progress
 * 0x55, runs func_80161D20(frontSelectionState) and func_801636A0(3, 1) and advances to
 * 0x19. Sub-state 25, once the predicate func_80163EA0 answers a nonzero low
 * byte, queues activateFrontendSelection(frontSelectionState, 0x64, 8), advances the progress byte
 * and the sub-state byte to 0x1A. Sub-state 26 waits for progress 0x58, runs
 * releaseFrontendOverlay, resets the primary state byte and the sub-state byte to 0 and
 * clears bit 0x80 of D_80146258.
 * It takes no arguments and returns nothing; its 0x18-byte frame only keeps
 * $ra across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState3Selector(void) {
  u8 *slot;
  u8 index;
  u16 *countdown;

  switch (D_80146875) {
  case 0:
    if (frontModeGateState != 0u) {
      break;
    }
    startFrontendAction(1);
    D_80143BB0 = 2;
    D_80146875 = 1;
    break;
  case 1:
    if (D_80143BB0 == 2u) {
      break;
    }
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    func_801BE1B0(0);
    func_801C601C(0);
    D_80146875 = 2;
    break;
  case 2:
    if (g_ScenarioProgress != 0x22u) {
      break;
    }
    D_8014832E = 0;
    queueFrontendCue(0x203);
    frontStepCountdownState = 0x2D;
    D_80146875 = 3;
    break;
  case 3:
    countdown = &frontStepCountdownState;
    *countdown = *countdown - 1;
    if (*countdown != 0u) {
      break;
    }
    D_80146258 = D_80146258 & 0xFF7F;
    resolveFrontSelection(0x29, 0x230000, 0x2D0000, 5);
    D_80143F1F = 0x31;
    D_80146875 = 4;
    break;
  case 4:
    if (frontModeGateState != 0u) {
      break;
    }
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    g_ScenarioProgress = 1;
    D_80146875 = 5;
    break;
  case 5:
    if (g_ScenarioProgress != 2u) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x13;
      *(s32 *)(entryOriginXTable + (u32)slot[0] * 0x74u) = -0x2AA;
      *(s32 *)(entryOriginYTable + (u32)slot[0] * 0x74u) = D_801492DA;
      *(s32 *)(entryOriginZTable + (u32)slot[0] * 0x74u) = 0x200;
      frontEntryValueTable[(u32)slot[0] * 0x74u] = 0x80;
    }
    D_80146875 = 0x32;
    break;
  case 50:
    if (g_ScenarioProgress != 9u) {
      break;
    }
    triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
    activateFrontendSelection(0x55, 0x64, 8);
    D_80146875 = 6;
    break;
  case 6:
    if (g_ScenarioProgress != 0x18u) {
      break;
    }
    setSharedFlagBit(D_8014686C, 4);
    D_80146875 = 7;
    break;
  case 7:
    if (g_ScenarioProgress != 0x25u) {
      break;
    }
    setSharedFlagBit(D_8014686C, 3);
    scenarioWindowState = 0;
    func_801C16B8();
    releaseFrontendOverlay();
    D_80146875 = 8;
    break;
  case 8:
    if (scenarioWindowState != 0x15u) {
      break;
    }
    setSharedFlagBit(D_8014686C, 5);
    D_80146875 = 9;
    break;
  case 9:
    if (g_ScenarioProgress != 0x2Bu) {
      break;
    }
    D_80146258 = D_80146258 | 0x80;
    setSharedFlagBit(D_8014686C, 6);
    D_80146874 = 0;
    D_80146875 = 0;
    break;
  case 10:
    startFrontendSession();
    func_801BE1B0(5);
    D_80146875 = 0xB;
    break;
  case 11:
    if (g_ScenarioProgress != 0xFu) {
      break;
    }
    func_801BFE34(sharedPositionXState, sharedPositionYState, 0x10);
    func_801C7A54(0x10);
    D_80146875 = 0xC;
    break;
  case 12:
    if (g_ScenarioProgress < 0x14u) {
      break;
    }
    if (g_ScenarioProgress == 0x14u) {
      viewScaleState = 0x20;
      D_80146875 = 0xD;
      renderPairXState = D_80146004;
      D_8014930C = D_80146008;
    } else {
      setFrontLocalMode(0);
      D_80146875 = 0x14;
    }
    break;
  case 13:
    if (viewGateState != 0) {
      break;
    }
    g_ScenarioProgress = 0x15;
    D_80146875 = 0xE;
    break;
  case 14:
    if (g_ScenarioProgress != 0x1Du) {
      break;
    }
    func_80161D20(frontSelectionState);
    func_801636A0(3, 1);
    D_80146875 = 0xF;
    break;
  case 15: {
    u8 *progress;
    u8 value;

    if ((u8)func_80163EA0() == 0) {
      break;
    }
    activateFrontendSelection(frontSelectionState, 0x64, 8);
    progress = &g_ScenarioProgress;
    value = *progress + 1;
    D_80146875 = 0x10;
    *progress = value;
    break;
  }
  case 16: {
    u8 *limit = &g_ScenarioProgress;

    if (*limit != 0x1Fu) {
      break;
    }
    *limit = 0x58;
    D_80146875 = 0x1A;
    break;
  }
  case 20:
    if (frontModeGateState != 0u) {
      break;
    }
    renderPairXState = 0x5E0000;
    D_8014930C = 0x80000;
    viewScaleState = 0x20;
    frontStepCountdownState = 0x78;
    D_8014832E = 0;
    D_80146875 = 0x15;
    break;
  case 21:
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    startFrontendAction(0x32);
    D_80143BB0 = 2;
    D_80146875 = 0x16;
    break;
  case 22:
    if (D_80143BB0 == 2u) {
      break;
    }
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    func_801C16B8();
    g_ScenarioProgress = 0x51;
    D_80146875 = 0x17;
    break;
  case 23:
    if (frontModeGateState != 0u) {
      break;
    }
    D_80146875 = 0x18;
    break;
  case 24:
    if (g_ScenarioProgress != 0x55u) {
      break;
    }
    func_80161D20(frontSelectionState);
    func_801636A0(3, 1);
    D_80146875 = 0x19;
    break;
  case 25: {
    u8 *progress;
    u8 value;

    if ((u8)func_80163EA0() == 0) {
      break;
    }
    activateFrontendSelection(frontSelectionState, 0x64, 8);
    progress = &g_ScenarioProgress;
    value = *progress + 1;
    D_80146875 = 0x1A;
    *progress = value;
    break;
  }
  case 26:
    if (g_ScenarioProgress != 0x58u) {
      break;
    }
    releaseFrontendOverlay();
    D_80146874 = 0;
    D_80146875 = 0;
    D_80146258 = D_80146258 & 0xFF7F;
    break;
  }
}
