#include "bof3/bof3.h"

extern u16 frontModeGateState;
extern u8 D_80143BB0;
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
extern u8 D_80143F1F;
extern u16 D_80146258;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern s16 D_801492D8;
extern s16 D_801492DA;
extern s16 D_801492DC;
extern s16 D_8014932C;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[];
extern u8 frontEntryValueTable[];
extern u8 frontEntryStepTable[]; /* @source 0x80143FD4 */
extern u8 entryOriginXTable[];
extern u8 entryOriginYTable[];
extern u8 entryOriginZTable[];
extern u8 D_801FBFEC;
extern u32 D_80146144;
extern u32 D_80146148;
extern u16 D_8014614E;
extern u8 *workRecordPointerState; /* @source 0x80148208 */
extern u8 g_ScenarioProgress;

void setFrontLocalMode(u16 arg0);
void startFrontendAction(u32 action);
void setSharedFlagBit(u32 arg0, s32 arg1);
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void releaseFrontendOverlay(void);
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void queueFrontendCue(u32 arg0); /* @source 0x8015DF18 */
u8 findFreeRecord(void);
s16 sampleMapHeight(s32 x, s32 y);
void func_801BE1B0(u32 arg0);
void dispatchSceneHandler(u8 index);
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                 u32 context_b, u8 context_kind);

/* @source 0x801F9F18
 * @behavior Entry 6 of the nine-entry primary-state handler table at
 * 0x801FBF54 that the exact dispatcher callPrimaryStateHandler3 (0x801F8474)
 * selects with the shared primary state byte D_80146874 and calls with no
 * arguments, so no in-image jal targets 0x801F9F18 and the word at 0x801FBF6C is
 * its only reference: the sub-state switch of the overlay primary state 6
 * handler. It reads the shared sub-state byte D_80146875 with lbu, bounds it
 * against 0x1F with sltiu and dispatches through the thirty-one-word absolute
 * table at 0x801F6D7C in this payload's leading table data, whose entries for
 * sub-states 0x10..0x13 and 0x16..0x18 point at the body exit, so the body has
 * cases 0..0x0F, 0x14, 0x15 and 0x19..0x1E.
 *
 * Sub-state 0 seeds the front selector context (0x8F, 0x3A8000, 0x1F8000, 0x82)
 * through resolveFrontSelection and advances to 1. Sub-state 1, once the shared
 * progress byte g_ScenarioProgress reads 7, claims a front-end record through
 * findFreeRecord, publishes the returned index in D_801FBFEC and, unless it is
 * 0xFF, seeds the 0x74-byte row that index scales (+0 = 1, +5 = 0x13,
 * +0x64 = the signed channel word D_801492D8, +0x6C = 0x200, +9 = 0x20 and
 * +0x68 = D_801492DA) then advances to 2. Sub-states 2 and 7, while the claimed
 * record's flag byte at recordTable (+0) still carries bit 0, advance the
 * scratchpad-free progress byte and move the sub-state to 3 and 8. Sub-state 3,
 * once g_ScenarioProgress reads 0xE, sets bit 0x20 of D_8014686C, seeds the
 * selector context (0x8F, 0x98000, 0x518000, 0x28) and advances to 4.
 * Sub-state 4, once g_ScenarioProgress reads 0xD, sets bits 0x11 and 0x21 of
 * D_8014686C, seeds the selector context (0x8F, 0x350000, 0x330000, 0x84),
 * arms frontRequestKindState and D_80143F1F with 0xFF and advances to 5. Sub-state 5 waits
 * for the gate halfword frontModeGateState to clear, clears bit 0x20 of D_8014686C,
 * arms the countdown frontStepCountdownState with 0x3C and advances to 6. Sub-state 6
 * decrements that countdown and, at zero, runs setFrontLocalMode(1), arms the
 * effect bank D_8014832E with 0x1F, stores -0x1CE in D_801492D8 and -0x780 in
 * D_8014932C, claims a front-end record through findFreeRecord, publishes it in
 * D_801FBFEC and, unless it is 0xFF, seeds the row (+0 = 1, +5 = 0x31,
 * +0x64 = -0x2AA, +0x68 = D_801492DA, +0xC = 0, +9 = 0x3C and +0x6C = D_801492DC),
 * then advances to 7. Sub-state 8, once g_ScenarioProgress reads 0xB, claims a
 * record through findFreeRecord and, unless the index is 0xFF, sets its +0 byte
 * to 1 and its +5 byte to 0x81 before advancing to 9. Sub-state 9, once
 * g_ScenarioProgress reads 0xC, runs setFrontLocalMode(0) and advances to 0x0A.
 * Sub-state 0x0A waits on frontModeGateState, arms the countdown with 0x3C, clears the
 * effect bank and advances to 0x0B. Sub-state 0x0B decrements the countdown and,
 * at zero, runs queueFrontendCue(0x205), queues startFrontendAction(0x14), stores 2 in
 * D_80143BB0 and advances to 0x0C. Sub-state 0x0C, while D_80143BB0 leaves 2,
 * sets bits 0x22 and clears bit 0x21 of D_8014686C, seeds the selector context
 * (0x8F, 0x90000, 0x4C0000, 0x85), arms pendingEntryModeState and frontRequestKindState with 0xFF
 * and advances to 0x0D. Sub-state 0x0D waits on frontModeGateState, runs
 * setFrontLocalMode(1), arms the effect bank with 0x1F and advances to 0x0E.
 * Sub-state 0x0E, while frontModeGateState reads zero, advances the progress byte and
 * moves the sub-state to 0x0F. Sub-state 0x0F, while g_ScenarioProgress reads
 * zero, runs releaseFrontendOverlay, sets bit 0x12 of D_8014686C, clears D_80146874 and
 * D_80146875 and sets bit 0x10 of the mode-flag halfword D_80146258.
 * Sub-state 0x14 queues startFrontendAction(0x26), stores 2 in D_80143BB0 and
 * advances to 0x15. Sub-state 0x15, while D_80143BB0 leaves 2, runs
 * releaseFrontendOverlay and clears D_80146874 and D_80146875. Sub-state 0x19, while
 * D_80143BB0 leaves 2, runs dispatchSceneHandler(7) and func_801BE1B0(7), copies
 * the words at +0x34 and +0x38 of the workRecordPointerState record into D_80146144 and
 * D_80146148, stores the sampleMapHeight distance answer in D_8014614E, clears the
 * record's byte 0 and advances to 0x1A. Sub-state 0x1A, once g_ScenarioProgress
 * reads 2, sets bit 0x14 and clears bit 0x22 of D_8014686C, seeds the selector
 * context (0x8F, 0x78000, 0x508000, 0x88), arms pendingEntryModeState and frontRequestKindState with
 * 0xFF, clears the effect bank and advances to 0x1B. Sub-state 0x1B waits on
 * frontModeGateState, arms the effect bank with 0x1F, queues startFrontendAction(0x2A),
 * stores 2 in D_80143BB0 and advances to 0x1C. Sub-state 0x1C, while
 * D_80143BB0 leaves 2, sets bit 0x15 of D_8014686C, seeds the selector context
 * (0x8F, 0xC8000, 0x218000, 0x89) and advances to 0x1D. Sub-state 0x1D, once
 * g_ScenarioProgress reads 0xA, advances to 0x1E. Sub-state 0x1E, while
 * g_ScenarioProgress reads zero, runs releaseFrontendOverlay, clears bit 4 of D_80146258,
 * sets bit 0x16 of D_8014686C and clears both state bytes. It takes no
 * arguments, returns nothing and its 0x18-byte frame keeps only $ra.
 *
 * Name evidence: the dispatcher callPrimaryStateHandler3, the nine-entry table
 * at 0x801FBF54 and the entry-6 word at 0x801FBF6C match the naming of the
 * exact siblings statePrimary2Substeps (0x801F873C), statePrimary5Substeps
 * (0x801F9A44), statePrimary7Substeps (0x801FA844) and statePrimary8Substeps
 * (0x801FB1B4); the 0x74-byte record seed and its claim through findFreeRecord
 * follow the exact sibling claimSelectorContextBank (0x801F84B8) and the shared
 * front-selector context seeder resolveFrontSelection (0x8019FA28).
 *
 * Clone declined: a scan of this 0x92C-byte body over all 398 extracted
 * payloads under out/binaries matched this span alone, at offset 0x3318 of
 * emi/scenario/scena13/00.bin, so no byte-identical or relocation-different
 * twin exists. Data classification declined: the span opens with the shared
 * sub-state load and a jump-table dispatch and closes with `jr $ra`, so it is a
 * function rather than a table; carve declined for the same reason.
 * The thirty-one-word jump table at 0x801F6D7C (size 0x7C) is given a
 * matching.section_placements row in this target's target.toml beside the six
 * placements of the other sub-state switches.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary6Substeps(void) {
  switch (D_80146875) {
  case 0:
    resolveFrontSelection(0x8F, 0x3A8000, 0x1F8000, 0x82);
    D_80146875 = 1;
    break;
  case 1: {
    u8 index;
    u8 slot;
    s32 chan;

    if (g_ScenarioProgress != 7) {
      break;
    }
    index = findFreeRecord();
    D_801FBFEC = index;
    if (index == 0xFF) {
      break;
    }
    recordTable[(u32)index * 116] = 1;
    frontEntryHandlerState[(u32)D_801FBFEC * 116] = 0x13;
    slot = D_801FBFEC;
    *(s32 *)(entryOriginXTable + (u32)slot * 116) = (s32)D_801492D8;
    chan = D_801492DA;
    *(s32 *)(entryOriginZTable + (u32)slot * 116) = 0x200;
    frontEntryValueTable[(u32)slot * 116] = 0x20;
    *(s32 *)(entryOriginYTable + (u32)slot * 116) = chan;
    D_80146875 = 2;
    break;
  }
  case 2: {
    u8 *progress;

    if ((recordTable[(u32)D_801FBFEC * 116] & 1) != 0) {
      break;
    }
    progress = &g_ScenarioProgress;
    D_80146875 = 3;
    *progress = *progress + 1;
    break;
  }
  case 3:
    if (g_ScenarioProgress != 0xE) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x20);
    resolveFrontSelection(0x8F, 0x98000, 0x518000, 0x28);
    D_80146875 = 4;
    break;
  case 4:
    if (g_ScenarioProgress != 0xD) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x11);
    setSharedFlagBit(D_8014686C, 0x21);
    resolveFrontSelection(0x8F, 0x350000, 0x330000, 0x84);
    frontRequestKindState = 0xFF;
    D_80143F1F = 0xFF;
    D_80146875 = 5;
    break;
  case 5:
    if (frontModeGateState != 0) {
      break;
    }
    clearSharedFlagBit(D_8014686C, 0x20);
    frontStepCountdownState = 0x3C;
    D_80146875 = 6;
    break;
  case 6: {
    u16 *countdown = &frontStepCountdownState;
    u8 index;
    u8 slot;
    s32 da;
    s32 dc;

    if (--*countdown != 0u) {
      break;
    }
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    D_801492D8 = -0x1CE;
    D_8014932C = -0x780;
    index = findFreeRecord();
    D_801FBFEC = index;
    if (index != 0xFF) {
      recordTable[(u32)index * 116] = 1;
      frontEntryHandlerState[(u32)D_801FBFEC * 116] = 0x31;
      slot = D_801FBFEC;
      *(s32 *)(entryOriginXTable + (u32)slot * 116) = -0x2AA;
      da = D_801492DA;
      *(s32 *)(entryOriginYTable + (u32)slot * 116) = da;
      dc = D_801492DC;
      *(s32 *)(frontEntryStepTable + (u32)slot * 116) = 0;
      frontEntryValueTable[(u32)slot * 116] = 0x3C;
      *(s32 *)(entryOriginZTable + (u32)slot * 116) = dc;
    }
    D_80146875 = 7;
    break;
  }
  case 7: {
    u8 *progress;

    if ((recordTable[(u32)D_801FBFEC * 116] & 1) != 0) {
      break;
    }
    progress = &g_ScenarioProgress;
    D_80146875 = 8;
    *progress = *progress + 1;
    break;
  }
  case 8: {
    u8 index;

    if (g_ScenarioProgress != 0xB) {
      break;
    }
    index = findFreeRecord();
    D_801FBFEC = index;
    if (index != 0xFF) {
      recordTable[(u32)index * 116] = 1;
      frontEntryHandlerState[(u32)D_801FBFEC * 116] = 0x81;
    }
    D_80146875 = 9;
    break;
  }
  case 9:
    if (g_ScenarioProgress != 0xC) {
      break;
    }
    setFrontLocalMode(0);
    D_80146875 = 0xA;
    break;
  case 10:
    if (frontModeGateState != 0) {
      break;
    }
    frontStepCountdownState = 0x3C;
    D_8014832E = 0;
    D_80146875 = 0xB;
    break;
  case 11: {
    u16 *countdown = &frontStepCountdownState;

    if (--*countdown != 0u) {
      break;
    }
    queueFrontendCue(0x205);
    startFrontendAction(0x14);
    D_80143BB0 = 2;
    D_80146875 = 0xC;
    break;
  }
  case 12:
    if (D_80143BB0 == 2) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x22);
    clearSharedFlagBit(D_8014686C, 0x21);
    resolveFrontSelection(0x8F, 0x90000, 0x4C0000, 0x85);
    pendingEntryModeState = 0xFF;
    frontRequestKindState = 0xFF;
    D_80146875 = 0xD;
    break;
  case 13:
    if (frontModeGateState != 0) {
      break;
    }
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    D_80146875 = 0xE;
    break;
  case 14: {
    u8 *progress;

    if (frontModeGateState != 0) {
      break;
    }
    progress = &g_ScenarioProgress;
    D_80146875 = 0xF;
    *progress = *progress + 1;
    break;
  }
  case 15:
    if (g_ScenarioProgress != 0) {
      break;
    }
    releaseFrontendOverlay();
    setSharedFlagBit(D_8014686C, 0x12);
    D_80146874 = 0;
    D_80146875 = 0;
    D_80146258 |= 0x10;
    break;
  case 20:
    startFrontendAction(0x26);
    D_80143BB0 = 2;
    D_80146875 = 0x15;
    break;
  case 21:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    D_80146874 = 0;
    D_80146875 = 0;
    break;
  case 25: {
    u8 *work;
    u8 *commit;

    if (D_80143BB0 == 2) {
      break;
    }
    dispatchSceneHandler(7);
    func_801BE1B0(7);
    work = workRecordPointerState;
    D_80146144 = *(u32 *)(work + 0x34);
    D_80146148 = *(u32 *)(work + 0x38);
    D_8014614E = sampleMapHeight(D_80146144, D_80146148);
    commit = workRecordPointerState;
    *commit = 0;
    D_80146875 = 0x1A;
    break;
  }
  case 26:
    if (g_ScenarioProgress != 2) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x14);
    clearSharedFlagBit(D_8014686C, 0x22);
    resolveFrontSelection(0x8F, 0x78000, 0x508000, 0x88);
    pendingEntryModeState = 0xFF;
    frontRequestKindState = 0xFF;
    D_8014832E = 0;
    D_80146875 = 0x1B;
    break;
  case 27:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0x1F;
    startFrontendAction(0x2A);
    D_80143BB0 = 2;
    D_80146875 = 0x1C;
    break;
  case 28:
    if (D_80143BB0 == 2) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x15);
    resolveFrontSelection(0x8F, 0xC8000, 0x218000, 0x89);
    D_80146875 = 0x1D;
    break;
  case 29:
    if (g_ScenarioProgress != 0xA) {
      break;
    }
    D_80146875 = 0x1E;
    break;
  case 30:
    if (g_ScenarioProgress != 0) {
      break;
    }
    releaseFrontendOverlay();
    D_80146258 = (u16)(D_80146258 & 0xFFEFu);
    setSharedFlagBit(D_8014686C, 0x16);
    D_80146874 = 0;
    D_80146875 = 0;
    break;
  }
}
