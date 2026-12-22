#include "bof3/bof3.h"

extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 @kind function */

/* Shared scenario progress byte the progress-gated arms compare against 1, 2,
 * 3, 5, 7, 8, 9, 0xB, 0xD, 0xE, 0xF, 0x15 and 0x31, that five arms increment,
 * that the 0x26 and 0x2B arms clear and that the 0xF arm clears.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared front-end phase byte: the action arms publish 2 in it and the 0x20,
 * 0x24, 0x28, 0x2D and 0x2C arms return while it still reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared primary state byte of the front-end state tuple, cleared by the 0x36
 * arm.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the same tuple and the switch operand of
 * this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared tick halfword the nine countdown arms decrement and the 3, 4, 6, 0x10,
 * 0x11, 0x15, 0x17, 0x1C, 0x35 arms seed.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared flag-bank word the seeding arms hand to the bit helper; the 0x29 arm
 * also tests the bit bank at 0x80144F28.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;
/* @source 0x80144F28 @kind data
 */
extern u8 exeFlagBank;

/* Shared gate halfword the nine action arms wait to clear.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode byte the action arms publish 0, 0xFB or 0x1F in.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared world-flag halfword whose bit 3 the 0x36 arm clears.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared flag byte the 0x36 arm clears. */
extern u8 D_80143F49; /* @source 0x80143F49 @kind data */

/* Shared frame counter byte the epilogue hands to addShiftedFrameDelta and the
 * 0x17, 0x19, 0x2F arms seed; the 0x17 and 0x19 arms also raise the flag byte
 * D_801FE750 that the 0x18 arm clears. */
extern u8 D_801FE754; /* @source 0x801FE754 @kind data */
/* @source 0x801FE750 @kind data
 */
extern u8 D_801FE750;

/* Shared position halfwords the four move arms hand to the overlay move helper.
 * @source 0x801492D8 @kind data
 */
extern s16 D_801492D8;
/* @source 0x801492DA @kind data
 */
extern s16 D_801492DA;
/* @source 0x801492DC @kind data
 */
extern s16 D_801492DC;

/* Shared selector bytes the selector-context requests and the action arms
 * publish.
 * @source 0x80143F1D @kind data
 */
extern u8 frontRequestKindState;
/* @source 0x80143F1E @kind data
 */
extern u8 pendingEntryModeState;
/* @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Shared status halfword the 0x31 arm compares against 0x781. */
extern s16 D_8014932C; /* @source 0x8014932C @kind data */

/* Shared status byte the 0x2A arm publishes 2 in. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* Shared 0x74-byte field-record table: the object byte findFreeRecord answers
 * selects the row whose occupancy byte and byte 5 colour the 2, 7, 0xB, 0x10,
 * 0x16, 0x1A and 0x1C arms seed, and whose occupancy bit 0 the 6 and 0xD arms
 * test.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind data
 */
extern u8 frontEntryHandlerState[];

/* Shared object-index byte the 6 and 0xD arms read. */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */
/* Shared flag cell the 0x11 arm clears. */
extern u8 D_801FE74C; /* @source 0x801FE74C @kind data */

u8 findFreeRecord(void);
u8 func_801BE1B0(u32 arg0);
u8 claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u32 arg5);
void func_80161BBC(s32 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendAction(s32 action_id);
void func_8019FA28(u16 arg0, u32 arg1, u32 arg2, u8 arg3);
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void func_8015D404(u32 arg0, s32 arg1);
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 @kind function */
void func_801BFE34(s32 arg0, s32 arg1, s32 arg2);
void func_801C7A54(s32 arg0);
void func_801A78F8(void);
void cycleRandomCountdown(void);
void addShiftedFrameDelta(u32 arg0);
void func_801F32D4(void);

/* @source 0x801FCBAC
 * @behavior Primary-state handler of this overlay: entry 6 of the seven-word
 * handler table at 0x801FE678 that callProgressHandler5 selects with the
 * shared primary state byte D_80146874, and the switch over the shared
 * secondary sub-state byte D_80146875 through this payload's 55-slot jump
 * table at 0x801F6E5C with an unsigned bound of 0x37, sub-state 0xE falling
 * through to the trailing addShiftedFrameDelta(D_801FE754) call. It steps
 * the overlay's closing stage chain through the cycleRandomCountdown arms,
 * the recordTable row seeds and the selector-context requests, ending with
 * the 0x36 reset tail that clears D_80146874, D_80146875 and D_80143F49.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary6ChainSteps(void) {
  switch (D_80146875) {
  case 0: {
    u8* progress;

    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0xFB;
    setFrontLocalMode(1);
    D_80146875 = 1;
    progress = &g_ScenarioProgress;
    (*progress)++;
    func_80161FDC(0x293);
    break;
  }
  case 1:
    if (func_80162D00() == 0) {
      break;
    }
    if (g_ScenarioProgress != 5) {
      break;
    }
    func_80161BBC(0x5F);
    D_80146875 = 2;
    break;
  case 2: {
    u8 index;

    if (g_ScenarioProgress != 8) {
      break;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74U] = 1;
      frontEntryHandlerState[(u32)index * 0x74U] = 0xA9;
    }
    D_80146875 = 3;
    break;
  }
  case 3:
    if (g_ScenarioProgress != 9) {
      break;
    }
    frontStepCountdownState = 0x1E;
    D_80146875 = 4;
    break;
  case 4: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      break;
    }
    D_80146875 = 5;
    progress = &g_ScenarioProgress;
    (*progress)++;
    break;
  }
  case 5:
    if (g_ScenarioProgress != 0xB) {
      break;
    }
    if (func_80162D00() == 0) {
      break;
    }
    if (claimSignedVectorRecord(0x31, D_801492D8, D_801492DA, D_801492DC, 0x20,
                                0x380) == 0) {
      break;
    }
    activateFrontendSelection(0x5F, 0x64, 8);
    D_80146875 = 6;
    break;
  case 6:
    if ((recordTable[(u32)D_801FE748 * 0x74U] & 1) != 0) {
      break;
    }
    frontStepCountdownState = 0x1E;
    D_80146875 = 7;
    break;
  case 7: {
    u16* counter = &frontStepCountdownState;
    u8 index;

    if (--*counter != 0) {
      break;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74U] = 1;
      frontEntryHandlerState[(u32)index * 0x74U] = 0xA8;
    }
    D_8014832E = 0x1F;
    func_801BFE34(0x170000, 0x120000, 0x22);
    D_80146875 = 8;
    break;
  }
  case 8: {
    u8* progress = &g_ScenarioProgress;

    D_80146875 = 9;
    (*progress)++;
    break;
  }
  case 9:
    if (g_ScenarioProgress != 0xD) {
      break;
    }
    D_80146875 = 0xA;
    break;
  case 0xA:
    if (g_ScenarioProgress != 0xE) {
      break;
    }
    func_8015D4F8(0, 0, 0x64, 0x10);
    D_80146875 = 0xB;
    break;
  case 0xB: {
    u8 index;

    if (g_ScenarioProgress != 0xF) {
      break;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74U] = 1;
      frontEntryHandlerState[(u32)index * 0x74U] = 0xAA;
    }
    func_8015D404(0, 0);
    frontStepCountdownState = 4;
    D_80146875 = 0xC;
    break;
  }
  case 0xC: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      break;
    }
    if (claimSignedVectorRecord(0x31, D_801492D8, D_801492DA, D_801492DC, 0x20,
                                0) == 0) {
      break;
    }
    D_80146875 = 0xD;
    break;
  }
  case 0xD:
    if ((recordTable[(u32)D_801FE748 * 0x74U] & 1) != 0) {
      break;
    }
    func_801C7A54(0x37);
    D_80146875 = 0xE;
    break;
  case 0xF:
    if (func_80162D00() == 0) {
      break;
    }
    g_ScenarioProgress = 0;
    func_80161FDC(0x294);
    func_801BE1B0(1);
    D_80146875 = 0x10;
    break;
  case 0x10: {
    u8 index;

    if (func_80162D00() == 0) {
      break;
    }
    if (g_ScenarioProgress != 1) {
      break;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74U] = 1;
      frontEntryHandlerState[(u32)index * 0x74U] = 0xAB;
    }
    frontStepCountdownState = 0x3C;
    D_80146875 = 0x11;
    break;
  }
  case 0x11: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      break;
    }
    D_801FE74C = 0;
    cycleRandomCountdown();
    queueFrontendCue(0x206);
    *counter = 0x3C;
    D_80146875 = 0x12;
    break;
  }
  case 0x12: {
    u16* counter = &frontStepCountdownState;

    if (--*counter == 0) {
      g_ScenarioProgress = 2;
      D_80146875 = 0x13;
    }
    cycleRandomCountdown();
    break;
  }
  case 0x13:
    if (g_ScenarioProgress == 0) {
      frontStepCountdownState = 0x3C;
      D_80146875 = 0x14;
    }
    cycleRandomCountdown();
    break;
  case 0x14: {
    u16* counter = &frontStepCountdownState;

    if (--*counter == 0) {
      setFrontLocalMode(0);
      D_80146875 = 0x15;
    }
    cycleRandomCountdown();
    break;
  }
  case 0x15:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    queueFrontendCue(0x206);
    frontStepCountdownState = 0x78;
    D_80146875 = 0x16;
    break;
  case 0x16: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x13);
    func_8019FA28(0xAE, 0x350000, 0x270000, 0);
    pendingEntryModeState = 0xFF;
    D_80143F1F = 0xFF;
    D_80146875 = 0x17;
    break;
  }
  case 0x17:
    if (g_ScenarioProgress != 3) {
      break;
    }
    func_80161BBC(0x5F);
    D_801FE750 = 1;
    D_801FE754 = 4;
    queueFrontendCue(0x205);
    frontStepCountdownState = 8;
    D_80146875 = 0x18;
    break;
  case 0x18: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      break;
    }
    D_801FE750 = 0;
    D_80146875 = 0x19;
    progress = &g_ScenarioProgress;
    (*progress)++;
    break;
  }
  case 0x19:
    if (g_ScenarioProgress != 7) {
      break;
    }
    activateFrontendSelection(0x5F, 0x64, 8);
    D_801FE750 = 1;
    D_801FE754 = 3;
    D_80146875 = 0x1A;
    break;
  case 0x1A: {
    u8 index;

    if (g_ScenarioProgress != 9) {
      break;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74U] = 1;
      frontEntryHandlerState[(u32)index * 0x74U] = 0xAD;
    }
    D_80146875 = 0x1B;
    break;
  }
  case 0x1B:
    if (g_ScenarioProgress != 0xB) {
      break;
    }
    func_8019FA28(0xC6, 0x170000, 0x120000, 0x82);
    D_80143F1F = 0x5F;
    D_80146875 = 0x1C;
    break;
  case 0x1C: {
    u8 index;

    if (g_ScenarioProgress != 1) {
      break;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74U] = 1;
      frontEntryHandlerState[(u32)index * 0x74U] = 0xAE;
    }
    frontStepCountdownState = 0xC;
    D_80146875 = 0x1D;
    break;
  }
  case 0x1D: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      break;
    }
    D_80146875 = 0x1E;
    progress = &g_ScenarioProgress;
    (*progress)++;
    break;
  }
  case 0x1E:
    if (g_ScenarioProgress != 0) {
      break;
    }
    setFrontLocalMode(0);
    D_80146875 = 0x1F;
    break;
  case 0x1F:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    startFrontendAction(0xA);
    D_80143BB0 = 2;
    D_80146875 = 0x20;
    break;
  case 0x20:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0x21;
    break;
  case 0x21:
    setSharedFlagBit(D_8014686C, 0x14);
    func_8019FA28(0xAE, 0x340000, 0x270000, 0x94);
    pendingEntryModeState = 0xFF;
    D_80143F1F = 0x5F;
    D_80146875 = 0x22;
    break;
  case 0x22:
    if (g_ScenarioProgress != 3) {
      break;
    }
    setFrontLocalMode(0);
    D_80146875 = 0x23;
    break;
  case 0x23:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    startFrontendAction(0x6B);
    D_80143BB0 = 2;
    D_80146875 = 0x24;
    break;
  case 0x24:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0x25;
    break;
  case 0x25:
    func_8019FA28(0xC6, 0x170000, 0x120000, 0x82);
    pendingEntryModeState = 0xFF;
    D_80143F1F = 0x5F;
    D_80146875 = 0x26;
    break;
  case 0x26: {
    u8* progress = &g_ScenarioProgress;

    if (*progress != 1) {
      break;
    }
    *progress = 0;
    setFrontLocalMode(0);
    D_80146875 = 0x27;
    break;
  }
  case 0x27:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    startFrontendAction(0xC);
    D_80143BB0 = 2;
    D_80146875 = 0x28;
    break;
  case 0x28:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0x29;
    break;
  case 0x29:
    setSharedFlagBit(D_8014686C, 0x15);
    setSharedFlagBit((u32)&exeFlagBank, 0x58);
    func_8019FA28(0xAD, 0x2E0000, 0x610000, 0);
    pendingEntryModeState = 0xFF;
    D_80143F1F = 0xA1;
    D_80146875 = 0x2A;
    break;
  case 0x2A:
    if (g_ScenarioProgress != 1) {
      break;
    }
    overlayDrawMode = 2;
    D_80146875 = 0x2B;
    break;
  case 0x2B: {
    u8* progress = &g_ScenarioProgress;

    if (*progress != 3) {
      break;
    }
    *progress = 0;
    setFrontLocalMode(0);
    D_80146875 = 0x2C;
    break;
  }
  case 0x2C:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    startFrontendAction(0xC);
    D_80143BB0 = 2;
    D_80146875 = 0x2D;
    break;
  case 0x2D:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0x2E;
    break;
  case 0x2E:
    func_8019FA28(0xC6, 0x170000, 0x120000, 0x82);
    pendingEntryModeState = 0xFF;
    D_80143F1F = 0x5F;
    D_80146875 = 0x2F;
    break;
  case 0x2F:
    if (g_ScenarioProgress != 2) {
      break;
    }
    D_801FE754 = 3;
    D_80146875 = 0x30;
    break;
  case 0x30:
    if (g_ScenarioProgress != 3) {
      break;
    }
    if (claimSignedVectorRecord(0x31, D_801492D8, D_801492DA, D_801492DC, 0x80,
                                0xB00) == 0) {
      break;
    }
    D_80146875 = 0x31;
    break;
  case 0x31:
    if (D_8014932C < 0x781) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x16);
    func_8019FA28(0x95, 0x80000, 0xC0000, 0x82);
    pendingEntryModeState = 8;
    frontRequestKindState = 9;
    D_80143F1F = 0x5F;
    D_80146875 = 0x32;
    break;
  case 0x32:
    if (frontModeGateState != 0) {
      break;
    }
    D_80146875 = 0x33;
    break;
  case 0x33:
    if (g_ScenarioProgress == 0x15) {
      func_8015D4F8(0, 0, 0x64, 8);
      queueFrontendCue(2);
      setFrontLocalMode(0xF);
      D_80146875 = 0x34;
    }
    func_801F32D4();
    break;
  case 0x34:
    if (frontModeGateState != 0) {
      break;
    }
    func_8015D404(0, 0);
    D_8014832E = 0;
    setFrontLocalMode(0x10);
    D_80146875 = 0x35;
    break;
  case 0x35:
    if (frontModeGateState != 0) {
      break;
    }
    frontStepCountdownState = 0x96;
    D_80146875 = 0x36;
    break;
  case 0x36: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      break;
    }
    func_8019FA28(0xC7, 0xB60000, 0x128000, 7);
    D_80146874 = 0;
    D_80146875 = 0;
    D_80143F49 = 0;
    D_80146258 &= 0xFFF7;
    func_801A78F8();
    break;
  }
  }
  addShiftedFrameDelta(D_801FE754);
}
