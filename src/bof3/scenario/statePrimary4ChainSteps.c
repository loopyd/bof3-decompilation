#include "bof3/bof3.h"

/* Shared scenario progress byte the progress-gated arms compare against 0xF,
 * 0x11, 0x12, 0x14, 0x15, 0x16, 0x2B, 1, 2, 0xD, 0x1F, 0x3F and 0x26, that
 * three arms increment and that the 0x12 arm seeds with 1.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared front-end phase byte: the 0x11 action arm publishes 2 in it and the
 * 0x12 arm returns while it still reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared primary state byte of the front-end state tuple, cleared by the 0x18
 * reset tail.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the same tuple and the switch operand of
 * this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared tick halfword the three countdown arms decrement and the 0x2, 0x6,
 * 0xA, 0x13 and 0x14 arms seed.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared flag-bank word the seeding arms hand to the bit helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared scene-entry progress byte the 0x1, 0x2 and 0x3 arms wait on and the
 * 0x2 arm seeds with 0x18.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared gate halfword the 0x11 arm waits to clear.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode byte the 0x12 arm publishes 0x1F in.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared selection bytes the cue arms hand to the front-end helpers: 0xA and
 * 0xB read them and rewrite them to 0xFF.
 * @source 0x80145024 @kind data
 */
extern u8 D_80145024;
/* @source 0x801FE74C @kind data
 */
extern u8 D_801FE74C;

/* Shared selector bytes the selector-context requests and the 0xD, 0xE, 0xF,
 * 0x10 and 0xC arms publish.
 * @source 0x80143F1D @kind data
 */
extern u8 frontRequestKindState;
/* @source 0x80143F1E @kind data
 */
extern u8 pendingEntryModeState;
/* @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Shared position halfword the four move arms hand to the overlay move helper.
 * @source 0x801492DA @kind data
 */
extern s16 D_801492DA;

/* Shared 0x74-byte field-record table: the object byte findFreeRecord answers
 * selects the row whose occupancy byte, byte 5 colour and 0x0C/0x10/0x14/0x34/
 * 0x38/0x3C words the 1, 4 and 5 arms seed, and the record the 0xB arm bumps.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FC9 @kind data
 */
extern u8 entryStateTable[];
/* @source 0x80143FCD @kind data
 */
extern u8 frontEntryHandlerState[];

/* Shared object-index byte the 1, 4 and 5 arms publish before seeding the
 * record row. */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */

u8 claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s32 arg3, u8 arg4, u32 arg5);
u8 findFreeRecord(void);
u8 func_801BE1B0(u32 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void startFrontendAction(s32 action_id);
void func_8019FA28(u16 arg0, u32 arg1, u32 arg2, u8 arg3);
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void func_8015D404(u32 arg0, s32 arg1);
void func_80166F84(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
void func_80166F3C(u32 arg0, u32 arg1, u32 arg2);
void dispatchSceneHandler(s32 arg0);
void func_801C601C(s32 arg0);
void func_80161BBC(s32 arg0);
void claimActivateEntrySets(void);

/* @source 0x801FB788
 * @behavior Primary-state handler of this overlay: entry 4 of the seven-word
 * handler table at 0x801FE678 that callProgressHandler5 selects with the
 * shared primary state byte D_80146874, and the switch over the shared
 * secondary sub-state byte D_80146875 through this payload's 25-slot jump
 * table at 0x801F6D5C with an unsigned bound of 0x19. It steps the overlay's
 * stage chain through the D_80145024 selection handoffs, the recordTable row
 * seeds and the sampleMapHeight and activateFrontendSelection cue arms, ending with the
 * 0x18 reset tail that clears D_80146874 and D_80146875.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary4ChainSteps(void) {
  switch (D_80146875) {
  case 0:
    func_80161FDC(0x292);
    func_801BE1B0(0);
    D_80146875 = 1;
    return;
  case 1: {
    u8 index;

    if (D_80146867 != 0x10) {
      return;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      u8* rec = &recordTable[(u32)index * 0x74U];

      rec[0] = 1;
      rec[5] = 0x88;
      rec[6] = 1;
      *(u32*)(rec + 0x34) = 0x3B8000;
      *(u32*)(rec + 0x38) = 0x220000;
      *(u32*)(rec + 0x3C) = 0x08000000;
      *(u32*)(rec + 0x0C) = 0x3F8000;
      *(u32*)(rec + 0x10) = 0x220000;
      *(u32*)(rec + 0x14) = 0x06000000;
    }
    frontStepCountdownState = 0x20;
    D_80146875 = 2;
    return;
  }
  case 2: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      return;
    }
    D_80146867 = 0x18;
    D_80146875 = 3;
    return;
  }
  case 3:
    if (D_80146867 != 0) {
      return;
    }
    func_801BE1B0(7);
    D_80146875 = 4;
    return;
  case 4:
    if (func_80162D00() == 0) {
      return;
    }
    if (g_ScenarioProgress != 0xF) {
      return;
    }
    D_801FE748 = findFreeRecord();
    if (D_801FE748 != 0xFF) {
      recordTable[(u32)D_801FE748 * 0x74U] = 1;
      frontEntryHandlerState[(u32)D_801FE748 * 0x74U] = 0xA0;
    }
    func_8015D4F8(0, 0, 0x64, 0x10);
    D_80146875 = 5;
    return;
  case 5:
    if (g_ScenarioProgress != 0x11) {
      return;
    }
    D_801FE748 = findFreeRecord();
    if (D_801FE748 != 0xFF) {
      recordTable[(u32)D_801FE748 * 0x74U] = 1;
      frontEntryHandlerState[(u32)D_801FE748 * 0x74U] = 0x9F;
      D_80146875 = 6;
    }
    func_8015D404(0, 0);
    return;
  case 6:
    if (g_ScenarioProgress != 0x12) {
      return;
    }
    frontStepCountdownState = 0x1E;
    D_80146875 = 7;
    return;
  case 7: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      return;
    }
    func_80161BBC(0xA2);
    D_80146875 = 8;
    progress = &g_ScenarioProgress;
    (*progress)++;
    return;
  }
  case 8:
    if (g_ScenarioProgress != 0x14) {
      return;
    }
    if (func_80162D00() == 0) {
      return;
    }
    func_801C601C(1);
    D_80146875 = 9;
    return;
  case 9:
    if (g_ScenarioProgress != 0x15) {
      return;
    }
    D_80146875 = 0xA;
    return;
  case 0xA: {
    u8* slot;

    if (g_ScenarioProgress != 0x16) {
      return;
    }
    slot = &D_80145024;
    D_801FE74C = *slot;
    func_80166F84(7, 4, 2, 0);
    if (D_801FE74C != *slot) {
      D_801FE74C = *slot;
      *slot = 0xFF;
    } else {
      D_801FE74C = 0xFF;
    }
    frontStepCountdownState = 0x3C;
    D_80146875 = 0xB;
    return;
  }
  case 0xB: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (*counter == 0) {
      if (func_80162D00() == 0) {
        return;
      }
      if (D_801FE74C != 0xFF) {
        u8* slot = &D_80145024;

        *slot = D_801FE74C;
        dispatchSceneHandler(0);
        *slot = 0xFF;
        func_80166F3C(7, 4, 2);
        *slot = D_801FE74C;
      } else {
        dispatchSceneHandler(0);
      }
      func_801BE1B0(8);
      claimActivateEntrySets();
      progress = &g_ScenarioProgress;
      (*progress)++;
      activateFrontendSelection(0xA2, 0x64, 8);
      entryStateTable[(u32)D_801FE748 * 0x74U] =
          recordTable[(u32)D_801FE748 * 0x74U + 1] + 1;
      D_80146875 = 0xC;
    } else {
      (*counter)--;
    }
    return;
  }
  case 0xC:
    if (g_ScenarioProgress != 0x2B) {
      return;
    }
    if (func_80162D00() == 0) {
      return;
    }
    setSharedFlagBit(D_8014686C, 9);
    func_8019FA28(0xC4, 0x120000, 0x140000, 0x81);
    D_80143F1F = 0x95;
    D_80146875 = 0xD;
    return;
  case 0xD:
    if (g_ScenarioProgress != 1) {
      return;
    }
    func_8019FA28(0x2D, 0xF8000, 0x358000, 0x87);
    frontRequestKindState = 1;
    D_80143F1F = 0xA2;
    D_80146875 = 0xE;
    return;
  case 0xE:
    if (g_ScenarioProgress != 2) {
      return;
    }
    func_8019FA28(0xAE, 0x320000, 0x270000, 0x89);
    D_80143F1F = 0xA2;
    pendingEntryModeState = 0;
    D_80146875 = 0xF;
    return;
  case 0xF:
    if (g_ScenarioProgress != 0xD) {
      return;
    }
    setSharedFlagBit(D_8014686C, 0xA);
    func_8019FA28(0x98, 0x180000, 0x270000, 0x80);
    frontRequestKindState = 1;
    D_80143F1F = 0xA2;
    D_80146875 = 0x10;
    return;
  case 0x10:
    if (g_ScenarioProgress != 0) {
      return;
    }
    setSharedFlagBit(D_8014686C, 0xA);
    func_8019FA28(0xAE, 0x2F8000, 0x278000, 0x8A);
    frontRequestKindState = 0xFF;
    D_80143F1F = 0xFF;
    pendingEntryModeState = 0;
    D_80146875 = 0x11;
    return;
  case 0x11:
    if (frontModeGateState != 0) {
      return;
    }
    startFrontendAction(0x1E);
    D_80143BB0 = 2;
    D_80146875 = 0x12;
    return;
  case 0x12:
    if (D_80143BB0 == 2) {
      return;
    }
    if (func_80162D00() == 0) {
      return;
    }
    activateFrontendSelection(0xA2, 0x64, 8);
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    g_ScenarioProgress = 1;
    D_80146875 = 0x13;
    return;
  case 0x13: {
    u8* progress = &g_ScenarioProgress;

    if (*progress != 0x14) {
      return;
    }
    (*progress)++;
    frontStepCountdownState = 0x5A;
    D_80146875 = 0x14;
    return;
  }
  case 0x14: {
    u16* counter;

    if (g_ScenarioProgress != 0x26) {
      return;
    }
    counter = &frontStepCountdownState;
    if (--*counter != 0) {
      return;
    }
    claimSignedVectorRecord(0x13, -0x2AA, D_801492DA, 0x5E, 0x40, 0);
    D_80146875 = 0x15;
    return;
  }
  case 0x15:
    if (g_ScenarioProgress != 0x2B) {
      return;
    }
    claimSignedVectorRecord(0x13, -0x2AA, D_801492DA, 0x200, 0x28, 0);
    D_80146875 = 0x16;
    return;
  case 0x16:
    if (g_ScenarioProgress != 0x3C) {
      return;
    }
    func_80161BBC(0x79);
    D_80146875 = 0x17;
    return;
  case 0x17: {
    u8* progress = &g_ScenarioProgress;

    if (*progress != 0x3F) {
      return;
    }
    if (func_80162D00() == 0) {
      return;
    }
    D_80146875 = 0x18;
    (*progress)++;
    return;
  }
  case 0x18:
    if (g_ScenarioProgress != 0) {
      return;
    }
    releaseFrontendOverlay();
    setSharedFlagBit(D_8014686C, 0xB);
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  }
}
