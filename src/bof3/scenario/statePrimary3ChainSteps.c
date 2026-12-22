#include "bof3/bof3.h"

/* Shared scenario progress byte the progress-gated arms compare against 0xB,
 * 0xC, 0xE, 0x13, 3, 5, 6, 2, 1 or 0, that three arms increment and that two
 * reset tails clear.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared front-end phase byte: the two action arms publish 2 in it and the
 * 0x17 arm returns while it still reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared primary state byte of the front-end state tuple, cleared by the four
 * reset tails.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the same tuple and the switch operand of
 * this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared tick halfword: the three countdown arms decrement it once per frame
 * and four arms seed it with 0xF0 or 0xA.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared flag-bank word the seeding arms hand to the bit helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared flag-bank word the 4 arm tests bit 0x81 of.
 * @source 0x80144F28 @kind data
 */
extern u8 exeFlagBank;

/* Shared gate halfword the two action arms wait to clear.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode byte the action arms publish 0, 0x1F and 0x1F in.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared selection byte the 0x29 arm copies into D_80143F1F.
 * @source 0x80145029 @kind data
 */
extern u8 frontSelectionState;

/* Shared selector bytes the selector-context requests publish.
 * @source 0x80143F1E @kind data
 */
extern u8 pendingEntryModeState;
/* @source 0x80143F1D @kind data
 */
extern u8 frontRequestKindState;
/* @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Shared position halfword the two move arms hand to the overlay move helper.
 * @source 0x801492DA @kind data
 */
extern s16 D_801492DA;

/* Shared countdown halfword the 0x19 arm seeds with 0x5DC.
 * @source 0x8014932C @kind data
 */
extern u16 D_8014932C;

/* Shared status bytes the countdown and 0x19 arms publish mode 2 in.
 * @source 0x80149333 @kind data
 */
extern u8 D_80149333;
/* @source 0x8014933B @kind data
 */
extern u8 overlayDrawMode;

/* Shared 0x74-byte field-record table: the object byte findFreeRecord answers
 * selects the row whose occupancy byte and byte 5 the 2 arm seeds.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind data
 */
extern u8 frontEntryHandlerState[];

/* Shared object-index byte the 2 arm publishes before seeding the record row. */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */

u8 claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s32 arg3, u8 arg4, u32 arg5);
u8 findFreeRecord(void); /* @source 0x8019601C @kind function */
void func_80161FDC(u32 slot_id);
u8 func_801BE1B0(u32 arg0);
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 @kind function */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 @kind function */
void releaseFrontendOverlay(void); /* @source 0x8015C058 @kind function */
void startFrontendAction(s32 action_id); /* @source 0x80150224 @kind function */
void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC @kind function */
void func_8019FA28(u16 arg0, u32 arg1, u32 arg2, u8 arg3);
s32 func_80162D00(void);
void seedRaisedDistanceRecord(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4);

/* @source 0x801FAFA8
 * @behavior Primary-state handler of this overlay: entry 3 of the seven-word
 * handler table at 0x801FE678 that callProgressHandler5 selects with the
 * shared primary state byte D_80146874, and the switch over the shared
 * secondary sub-state byte D_80146875 through this payload's 53-slot jump
 * table at 0x801F6C84 with an unsigned bound of 0x35. It steps the overlay's
 * stage chain through the object-byte record seeds of recordTable, the
 * claimSignedVectorRecord, seedRaisedDistanceRecord and func_8019FA28 arms
 * and the four shared reset tails that clear D_80146874 and D_80146875.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary3ChainSteps(void) {
  switch (D_80146875) {
  case 0:
    func_80161FDC(0x291);
    func_801BE1B0(4);
    D_80146875 = 1;
    return;
  case 1:
    if (g_ScenarioProgress != 0xB) {
      return;
    }
    if (claimSignedVectorRecord(0x13, -0x32A, D_801492DA, 0x80, 0x70, 0) == 0) {
      return;
    }
    D_80146875 = 2;
    return;
  case 2:
    if (func_80162D00() == 0) {
      return;
    }
    if (g_ScenarioProgress != 0xC) {
      return;
    }
    D_801FE748 = findFreeRecord();
    if (D_801FE748 == 0xFF) {
      return;
    }
    recordTable[(u32)D_801FE748 * 0x74U] = 1;
    frontEntryHandlerState[(u32)D_801FE748 * 0x74U] = 0x9C;
    frontStepCountdownState = 0xF0;
    D_80146875 = 3;
    return;
  case 3: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      return;
    }
    overlayDrawMode = 2;
    D_80146875 = 4;
    return;
  }
  case 4:
    if (testSharedFlagBit((u32)&exeFlagBank, 0x81) == 0) {
      return;
    }
    if (claimSignedVectorRecord(0x13, -0x2AA, D_801492DA, 0x200, 0x3C, 0) == 0) {
      return;
    }
    D_80146875 = 5;
    return;
  case 5: {
    u8 i;
    u8 r;

    if ((recordTable[(u32)D_801FE748 * 0x74U] & 1) != 0) {
      return;
    }
    i = 5;
    do {
      r = func_801BE1B0(i);
      i++;
    } while (r != 0 && i < 9);
    D_80146875 = 6;
    return;
  }
  case 6:
    if (g_ScenarioProgress != 0xE) {
      return;
    }
    seedRaisedDistanceRecord(0x2E8000, 0x6D0000, 0, 0x13, 0);
    frontStepCountdownState = 0xA;
    D_80146875 = 7;
    return;
  case 7: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      return;
    }
    D_80146875 = 8;
    progress = &g_ScenarioProgress;
    (*progress)++;
    return;
  }
  case 8:
    if (g_ScenarioProgress != 0x13) {
      return;
    }
    frontStepCountdownState = 0xA;
    D_80146875 = 9;
    return;
  case 9: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      return;
    }
    progress = &g_ScenarioProgress;
    D_80146874 = 0;
    D_80146875 = 0;
    (*progress)++;
    return;
  }
  case 0xF:
    releaseFrontendOverlay();
    overlayDrawMode = 2;
    setSharedFlagBit(D_8014686C, 1);
    func_801BE1B0(9);
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  case 0x14:
    seedRaisedDistanceRecord(0x440000, 0x20000, 4, 0xFF, 0);
    g_ScenarioProgress = 1;
    func_801BE1B0(1);
    D_80146875 = 0x15;
    return;
  case 0x15:
    if (g_ScenarioProgress != 3) {
      return;
    }
    setFrontLocalMode(0);
    D_80146875 = 0x16;
    return;
  case 0x16:
    if (frontModeGateState != 0) {
      return;
    }
    D_8014832E = 0;
    startFrontendAction(3);
    D_80143BB0 = 2;
    D_80146875 = 0x17;
    return;
  case 0x17:
    if (D_80143BB0 == 2) {
      return;
    }
    D_80146875 = 0x18;
    return;
  case 0x18:
    setSharedFlagBit(D_8014686C, 2);
    func_8019FA28(0x58, 0x3E0000, 0x210000, 0x82);
    pendingEntryModeState = 0xFF;
    frontRequestKindState = 0xFF;
    D_80143F1F = 0x8E;
    D_80146875 = 0x19;
    return;
  case 0x19:
    if (frontModeGateState != 0) {
      return;
    }
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    D_8014932C = 0x5DC;
    D_80149333 = 2;
    D_80146875 = 0x1A;
    return;
  case 0x1A:
    if (g_ScenarioProgress != 5) {
      return;
    }
    func_8019FA28(0xAE, 0x440000, 0x38000, 0x82);
    pendingEntryModeState = 0;
    D_80146875 = 0x1B;
    return;
  case 0x1B: {
    u8* progress = &g_ScenarioProgress;

    if (*progress != 6) {
      return;
    }
    setSharedFlagBit(D_8014686C, 3);
    *progress = 0;
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  }
  case 0x1E:
    seedRaisedDistanceRecord(0x520000, 0x2F0000, 5, 2, 0);
    func_801BE1B0(3);
    D_80146875 = 0x1F;
    return;
  case 0x1F: {
    u8* progress = &g_ScenarioProgress;

    if (*progress != 2) {
      return;
    }
    setSharedFlagBit(D_8014686C, 4);
    *progress = 0;
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  }
  case 0x28:
    g_ScenarioProgress = 0xA;
    func_801BE1B0(4);
    D_80146875 = 0x29;
    return;
  case 0x29:
    if (g_ScenarioProgress != 0xC) {
      return;
    }
    setSharedFlagBit(D_8014686C, 5);
    func_8019FA28(0x3A, 0x140000, 0x10000, 0x81);
    D_80146875 = 0x2A;
    D_80143F1F = frontSelectionState;
    return;
  case 0x2A:
    if (g_ScenarioProgress != 0xE) {
      return;
    }
    func_8019FA28(0xAE, 0x250000, 0x3A0000, 0x85);
    D_80146875 = 0x2B;
    return;
  case 0x2B:
    if (g_ScenarioProgress != 0) {
      return;
    }
    releaseFrontendOverlay();
    setSharedFlagBit(D_8014686C, 6);
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  case 0x32:
    setSharedFlagBit(D_8014686C, 7);
    func_8019FA28(2, 0x1A0000, 0x170000, 0x87);
    frontRequestKindState = 0xFF;
    D_80143F1F = 0x8E;
    D_80146875 = 0x33;
    return;
  case 0x33:
    if (g_ScenarioProgress != 1) {
      return;
    }
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    D_80146875 = 0x34;
    return;
  case 0x34:
    if (g_ScenarioProgress != 2) {
      return;
    }
    releaseFrontendOverlay();
    setSharedFlagBit(D_8014686C, 8);
    func_8019FA28(0xAE, 0xA0000, 0x78000, 0x86);
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  }
}
