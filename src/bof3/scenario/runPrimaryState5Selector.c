#include "bof3/bof3.h"

/* Shared scenario progress byte of the main executable: every waiting arm of
 * this body compares it against a constant and two arms store 1 in it. */
extern u8 g_ScenarioProgress;
/* Shared scenario flag word of the main executable, passed whole to the shared
 * flag-bit setter. */
extern u32 D_8014686C;
/* Shared gate halfword of the main executable: sub-states 5 and 10 wait for it
 * to read zero. */
extern u16 frontModeGateState; /* @source 0x80143C40 */
/* Shared front-end mode byte of the main executable: mode 2 is busy, stops
 * sub-states 1, 6, 11 and 17 from acting and sub-states 0 and 16 wait for it. */
extern u8 D_80143BB0;
/* Shared front-end selector halfword of the main executable: sub-states 0 and
 * 16 watch it for 0x12 and 0x1F. */
extern u16 D_801490A8;
/* Shared mode halfword of the main executable: sub-state 1 clears its 0x100
 * bit, sub-states 3 and 4 raise its 0x80 bit and sub-state 17 clears it. */
extern u16 D_80146258;
/* Shared front-end allocator answer byte: the four claim arms publish the
 * index findFreeRecord answers there and re-read it for every record store,
 * because a store through the record table may alias the slot itself. */
extern u8 scratchpadTypeFlagsTable[]; /* @source 0x1F800000 @kind data */
extern u8 D_80146874;
extern u8 D_80146875;
/* Shared halfword countdown sub-states 2, 3, 6, 7, 8 and 9 arm and tick. */
extern u16 frontStepCountdownState;
/* Shared effect bank byte and the two tint channel bytes the sequence arms
 * seed. */
extern u8 D_8014832E;
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
/* Shared coordinate halfword the claim arms copy into the seeded row. */
extern s16 D_801492DA;

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses every field through its own
 * absolute symbol, because the original re-forms the base and adds the scaled
 * row offset for each access.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* Row byte 5, the entry handler selector seeded with 0x13 by the four claim
 * arms.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[];
/* Row byte 9, the entry state byte seeded by the four claim arms.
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
void func_8015C0B8(void);
void func_8015C100(void);
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void func_801BE1B0(u32 arg0);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
void func_801C601C(s32 arg0);

/* @source 0x801FA34C
 * @behavior Word 5 (the word stored at 0x801FCFF4) of the nine-word primary
 * state handler table at 0x801FCFE0 that dispatchPrimaryStateHandler
 * (0x801F92F4) indexes with the signed shared primary state byte D_80146874
 * and invokes with no arguments, so no in-image jal targets this address and
 * that table word is its only reference in this payload. It switches on the
 * shared sub-state byte D_80146875 through the eighteen-entry absolute jump
 * table jtbl_801F6D24_main at 0x801F6D24 in this payload leading table data,
 * bounded by sltiu against 0x12, and any other value returns without a store.
 * Every shared cell is written through its own canonical label, so the
 * original re-forms the shared base for each store and no local pointer
 * survives across a call.
 * Sub-state 0, while the mode byte D_80143BB0 reads 2, waits for the selector
 * halfword D_801490A8 to read 0x12 and then advances to 1. Sub-state 1, while
 * the mode byte reads anything but 2, returns the sub-state byte to 0 and
 * clears bit 0x100 of D_80146258. Sub-state 2 waits for progress 8, arms the
 * countdown frontStepCountdownState with 0xA, clears the effect bank byte D_8014832E and
 * advances to 3. Sub-state 3 ticks that countdown and, once it reads zero,
 * raises bit 0x80 of D_80146258, requests selector context seed 0x2D with the
 * context words 0x280000 and 0x220000 and kind 0x86 through
 * resolveFrontSelection, stores 1 in frontRequestKindState and 0xFF in pendingEntryModeState and
 * advances to 4. Sub-state 4 waits for progress 9, clears bit 0x80 of
 * D_80146258, requests seed 0x32 with the context words 0x290000 and 0x250000
 * and kind 5, stores 0xFE in frontRequestKindState and 0 in pendingEntryModeState and advances to 5.
 * Sub-state 5, once the gate halfword frontModeGateState reads zero, runs
 * startFrontendSession, func_8015C100 and startFrontendAction(0xA), parks the mode byte at 2
 * and advances to 6. Sub-state 6, while the mode byte reads anything but 2,
 * selects local mode 1 through setFrontLocalMode, arms the effect bank byte with
 * 0x1F, arms the countdown with 0x3C and advances to 7. Sub-state 7 ticks the
 * countdown and once it reads zero runs func_801C601C(1) and advances to 8.
 * Sub-state 8 waits for progress 2, asks the shared allocator findFreeRecord
 * for a front-end record index, publishes it in scratchpad byte 0 and, unless
 * the byte reads 0xFF, seeds the 0x74-byte row it selects with byte 0 = 1,
 * byte 5 = 0x13, word 0x64 = -0x2EC, word 0x68 = the shared coordinate
 * halfword D_801492DA, word 0x6C = 0x376 and byte 9 = 0x80, then arms the
 * countdown with 0x3C and advances to 9. Sub-state 9 waits for progress 3,
 * ticks that countdown and once it reads zero requests seed 0x32 with the
 * context words 0xB0000 and 0x610000 and kind 5, stores 0xFE in frontRequestKindState
 * and advances to 0xA. Sub-state 10, once the gate halfword clears, runs
 * func_8015C0B8 and startFrontendAction(0xB), parks the mode byte at 2 and advances
 * to 0xB. Sub-state 11, while the mode byte reads anything but 2, arms the
 * effect bank byte with 0x1F, selects local mode 1, runs dispatchSceneHandler(1) and
 * func_801BE1B0(3), stores 1 in the progress byte and advances to 0xC.
 * Sub-state 12 waits for progress 5, claims and seeds a row with byte 5 =
 * 0x13, word 0x64 = -0x1B8, word 0x68 = D_801492DA, word 0x6C = 0xB4 and byte 9
 * = 0x60, then advances to 0xD. Sub-state 13 waits for progress 6, claims and
 * seeds a row with byte 5 = 0x13, word 0x64 = -0x2AA, word 0x68 = D_801492DA,
 * word 0x6C = 0x200 and byte 9 = 0x60, then advances to 0xE. Sub-state 14
 * waits for progress 0x15, raises flag bit 0x19 of D_8014686C and requests
 * seed 0x32 with the context words 0x170000 and 0x360000 and kind 0x84, then
 * advances to 0xF. Sub-state 15 waits for progress 7, raises flag bit 0x1A,
 * returns the sub-state byte to 0 and runs releaseFrontendOverlay. Sub-state 16, while
 * the mode byte reads 2, waits for the selector halfword to read 0x1F and then
 * advances to 0x11. Sub-state 17, while the mode byte reads anything but 2,
 * resets the primary state byte and the sub-state byte to 0 and clears bit 0x80
 * of D_80146258.
 * It takes no arguments and returns nothing; its 0x18-byte frame only keeps
 * $ra across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState5Selector(void) {
  u8 *slot;
  u8 index;
  u16 *countdown;

  switch (D_80146875) {
  case 0:
    if (D_80143BB0 != 2u) {
      break;
    }
    if (D_801490A8 != 0x12u) {
      break;
    }
    D_80146875 = 1;
    break;
  case 1:
    if (D_80143BB0 != 2u) {
      D_80146875 = 0;
      D_80146258 = D_80146258 & 0xFEFF;
    }
    break;
  case 2:
    if (g_ScenarioProgress != 8u) {
      break;
    }
    frontStepCountdownState = 0xA;
    D_8014832E = 0;
    D_80146875 = 3;
    break;
  case 3:
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    D_80146258 = D_80146258 | 0x80;
    resolveFrontSelection(0x2D, 0x280000, 0x220000, 0x86);
    frontRequestKindState = 1;
    pendingEntryModeState = 0xFF;
    D_80146875 = 4;
    break;
  case 4:
    if (g_ScenarioProgress != 9u) {
      break;
    }
    D_80146258 = D_80146258 & 0xFF7F;
    resolveFrontSelection(0x32, 0x290000, 0x250000, 5);
    frontRequestKindState = 0xFE;
    pendingEntryModeState = 0;
    D_80146875 = 5;
    break;
  case 5:
    if (frontModeGateState != 0u) {
      break;
    }
    startFrontendSession();
    func_8015C100();
    startFrontendAction(0xA);
    D_80143BB0 = 2;
    D_80146875 = 6;
    break;
  case 6:
    if (D_80143BB0 == 2u) {
      break;
    }
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    frontStepCountdownState = 0x3C;
    D_80146875 = 7;
    break;
  case 7:
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    func_801C601C(1);
    D_80146875 = 8;
    break;
  case 8:
    if (g_ScenarioProgress != 2u) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x13;
      *(s32 *)(entryOriginXTable + (u32)slot[0] * 0x74u) = -0x2EC;
      *(s32 *)(entryOriginYTable + (u32)slot[0] * 0x74u) = D_801492DA;
      *(s32 *)(entryOriginZTable + (u32)slot[0] * 0x74u) = 0x376;
      frontEntryValueTable[(u32)slot[0] * 0x74u] = 0x80;
    }
    frontStepCountdownState = 0x3C;
    D_80146875 = 9;
    break;
  case 9:
    if (g_ScenarioProgress != 3u) {
      break;
    }
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    resolveFrontSelection(0x32, 0xB0000, 0x610000, 5);
    frontRequestKindState = 0xFE;
    D_80146875 = 0xA;
    break;
  case 10:
    if (frontModeGateState != 0u) {
      break;
    }
    func_8015C0B8();
    startFrontendAction(0xB);
    D_80143BB0 = 2;
    D_80146875 = 0xB;
    break;
  case 11:
    if (D_80143BB0 == 2u) {
      break;
    }
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    dispatchSceneHandler(1);
    func_801BE1B0(3);
    g_ScenarioProgress = 1;
    D_80146875 = 0xC;
    break;
  case 12:
    if (g_ScenarioProgress != 5u) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x13;
      *(s32 *)(entryOriginXTable + (u32)slot[0] * 0x74u) = -0x1B8;
      *(s32 *)(entryOriginYTable + (u32)slot[0] * 0x74u) = D_801492DA;
      *(s32 *)(entryOriginZTable + (u32)slot[0] * 0x74u) = 0xB4;
      frontEntryValueTable[(u32)slot[0] * 0x74u] = 0x60;
    }
    D_80146875 = 0xD;
    break;
  case 13:
    if (g_ScenarioProgress != 6u) {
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
      frontEntryValueTable[(u32)slot[0] * 0x74u] = 0x60;
    }
    D_80146875 = 0xE;
    break;
  case 14:
    if (g_ScenarioProgress != 0x15u) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x19);
    resolveFrontSelection(0x32, 0x170000, 0x360000, 0x84);
    D_80146875 = 0xF;
    break;
  case 15:
    if (g_ScenarioProgress != 7u) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x1A);
    D_80146875 = 0;
    releaseFrontendOverlay();
    break;
  case 16:
    if (D_80143BB0 != 2u) {
      break;
    }
    if (D_801490A8 != 0x1Fu) {
      break;
    }
    D_80146875 = 0x11;
    break;
  case 17:
    if (D_80143BB0 != 2u) {
      D_80146874 = 0;
      D_80146875 = 0;
      D_80146258 = D_80146258 & 0xFEFF;
    }
    break;
  }
}
