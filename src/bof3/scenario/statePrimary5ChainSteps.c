#include "bof3/bof3.h"

/* Shared scenario progress byte the progress-gated arms compare against 1, 3,
 * 4, 0x15, 0x1F, 0x2A and 0x31, that three arms increment and that the 0x10
 * arm seeds with 0x11.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared front-end phase byte: the two action arms publish 2 in it, the 0x22
 * arm publishes 6 in and resets it to 1, and the 0x10, 0x15 and 0x22 arms
 * return while it still reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared primary state byte of the front-end state tuple, cleared by case 0 and
 * seeded with 6 by the 0x24 arm.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the same tuple and the switch operand of
 * this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared tick halfword the six countdown arms decrement, two arms seed with
 * 0x3C and the 0x11 arm walks up to 0x20 before clearing it.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared flag-bank word the seeding arms hand to the bit helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared gate halfword the four action arms wait to clear.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode byte the 0x10 arm publishes 0x1F in and the 8, 0x13
 * and 0x21 arms clear bit 2 of or clear outright.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared world-flag halfword whose bit 0x800 the 0x18 arm waits for.
 * @source 0x80145AA4 @kind data
 */
extern u16 D_80145AA4;

/* Shared 0x98-byte-stride row table the 0x1F scan reads its id halfword from,
 * and the row status byte and timer word that scan writes.
 * @source 0x801468B4 @kind data
 */
extern u8 D_801468B4[];
/* @source 0x801468FF @kind data
 */
extern u8 D_801468FF[];
/* @source 0x80146906 @kind data
 */
extern u8 D_80146906[];

/* Shared flag byte the 0x23 arm raises. */
extern u8 D_80148660; /* @source 0x80148660 @kind data */

/* Shared selector bytes the selector-context requests and the 0x24 arm publish.
 * @source 0x80143F1D @kind data
 */
extern u8 frontRequestKindState;
/* @source 0x80143F1E @kind data
 */
extern u8 pendingEntryModeState;
/* @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Placement buffer the 0x19 arm hands to func_8014B954. */
extern u8 D_8014EA80[]; /* @source 0x8014EA80 @kind data */

/* Shared object-index byte the 6 and 0x16 arms publish before seeding the
 * record row. */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */

/* Shared record flag byte the 0x24 arm clears. */
extern u8 D_801FE750; /* @source 0x801FE750 @kind data */

/* Shared 0x74-byte field-record table: the object byte findFreeRecord answers
 * selects the row whose occupancy byte, byte 5 colour and 0x34/0x38/0x3C words
 * the 6, 0xB and 0x16 arms seed.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind data
 */
extern u8 frontEntryHandlerState[];
/* @source 0x80143FFC @kind data
 */
extern u8 effectGridXCoordinates[];
/* @source 0x80144000 @kind data
 */
extern u8 effectGridYCoordinates[];
/* @source 0x80144004 @kind data
 */
extern u8 effectRowGridSamples[];

u8 findFreeRecord(void);
u8 func_801BE1B0(u32 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void startFrontendAction(s32 action_id);
void func_80161BBC(s32 arg0);
void dispatchSceneHandler(s32 arg0);
void func_8019FA28(u16 arg0, u32 arg1, u32 arg2, u8 arg3);
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void func_8015D404(u32 arg0, s32 arg1);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
s32 blendPaletteChannels(u32 arg0);
s32 func_801ACE9C(u32 arg0);
void shutdownAudioRuntime(void); /* @source 0x8015CEBC */
void func_8014B954(u32 arg0);

/* @source 0x801FC1D8
 * @behavior Primary-state handler of this overlay: entry 5 of the seven-word
 * handler table at 0x801FE678 that callProgressHandler5 selects with the
 * shared primary state byte D_80146874, and the switch over the shared
 * secondary sub-state byte D_80146875 through this payload's 37-slot jump
 * table at 0x801F6DC4 with an unsigned bound of 0x25. It steps the overlay's
 * stage chain through the effectGridXCoordinates/0x80144000/0x80144004 row arm, the
 * blendPaletteChannels ramp and the D_801468B4 row scan, ending with the
 * 0x24 arm that clears D_80146875 after seeding D_80146874 with 6.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary5ChainSteps(void) {
  switch (D_80146875) {
  case 0:
    releaseFrontendOverlay();
    func_801BE1B0(0xF);
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  case 5:
    func_801BE1B0(0x10);
    D_80146875 = 6;
    return;
  case 6:
    if (g_ScenarioProgress != 1) {
      return;
    }
    D_801FE748 = findFreeRecord();
    if (D_801FE748 == 0xFF) {
      return;
    }
    recordTable[(u32)D_801FE748 * 0x74U] = 1;
    frontEntryHandlerState[(u32)D_801FE748 * 0x74U] = 0xA4;
    D_80146875 = 7;
    return;
  case 8: {
    u8* progress;

    D_80146875 = 9;
    D_8014832E &= 0xFB;
    progress = &g_ScenarioProgress;
    (*progress) += 1;
    return;
  }
  case 0xA:
    func_80161BBC(0x82);
    func_801BE1B0(0x11);
    D_80146875 = 0xB;
    return;
  case 0xB: {
    u8 index;

    if (g_ScenarioProgress != 0x15) {
      return;
    }
    if (func_80162D00() == 0) {
      return;
    }
    index = findFreeRecord();
    if (index != 0xFF) {
      u32 row;

      row = (u32)index * 0x74U;
      *(u32*)(effectGridXCoordinates + row) = 0x2F8000;
      recordTable[row] = 1;
      frontEntryHandlerState[row] = 0x1D;
      *(u32*)(effectGridYCoordinates + row) = 0x278000;
      *(u32*)(effectRowGridSamples + row) =
          sampleMapHeight(*(u32*)(effectGridXCoordinates + row), 0x278000) << 16;
    }
    activateFrontendSelection(0x82, 0x64, 8);
    frontStepCountdownState = 0x3C;
    D_80146875 = 0xC;
    return;
  }
  case 0xC: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    if (--*counter != 0) {
      return;
    }
    D_80146875 = 0xD;
    progress = &g_ScenarioProgress;
    (*progress)++;
    return;
  }
  case 0xD:
    if (g_ScenarioProgress != 0x1F) {
      return;
    }
    frontStepCountdownState = 0x3C;
    D_80146875 = 0xE;
    return;
  case 0xE: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      return;
    }
    setSharedFlagBit(D_8014686C, 0x12);
    func_8019FA28(0xAC, 0x178000, 0x210000, 0x8C);
    frontRequestKindState = 0xFF;
    D_80146875 = 0xF;
    return;
  }
  case 0xF:
    if (frontModeGateState != 0) {
      return;
    }
    startFrontendAction(0x2B);
    D_80143BB0 = 2;
    D_80146875 = 0x10;
    return;
  case 0x10: {
    u8* progress;

    if (D_80143BB0 == 2) {
      return;
    }
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    progress = &g_ScenarioProgress;
    D_80146875 = 0x11;
    (*progress)++;
    return;
  }
  case 0x11: {
    u16* counter;

    if (g_ScenarioProgress != 3) {
      return;
    }
    counter = &frontStepCountdownState;
    if (*counter < 0x20) {
      blendPaletteChannels(0);
      (*counter)++;
      return;
    }
    blendPaletteChannels(1);
    func_8015D4F8(0, 0, 0x64, 8);
    *counter = 0;
    D_80146875 = 0x12;
    return;
  }
  case 0x12:
    if (g_ScenarioProgress != 4) {
      return;
    }
    func_8015D404(0, 0);
    setFrontLocalMode(0xD);
    D_80146875 = 0x13;
    return;
  case 0x13:
    if (frontModeGateState != 0) {
      return;
    }
    frontStepCountdownState = 0x3C;
    D_8014832E = 0;
    D_80146875 = 0x14;
    return;
  case 0x14: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      return;
    }
    startFrontendAction(0x2D);
    D_80143BB0 = 2;
    D_80146875 = 0x15;
    return;
  }
  case 0x15:
    if (D_80143BB0 == 2) {
      return;
    }
    frontStepCountdownState = 0x3C;
    D_80146875 = 0x16;
    return;
  case 0x16: {
    u16* counter = &frontStepCountdownState;

    if (--*counter != 0) {
      return;
    }
    D_801FE748 = findFreeRecord();
    if (D_801FE748 != 0xFF) {
      recordTable[(u32)D_801FE748 * 0x74U] = 1;
      frontEntryHandlerState[(u32)D_801FE748 * 0x74U] = 0xA5;
    }
    D_80146875 = 0x17;
    return;
  }
  case 0x18:
    if ((D_80145AA4 & 0x800) == 0) {
      return;
    }
    setFrontLocalMode(0xD);
    D_80146875 = 0x19;
    return;
  case 0x19:
    if (frontModeGateState != 0) {
      return;
    }
    shutdownAudioRuntime();
    func_8014B954((u32)&D_8014EA80);
    return;
  case 0x1E:
    func_801BE1B0(0x12);
    func_80161BBC(0xA2);
    D_80146875 = 0x1F;
    return;
  case 0x1F: {
    u8 i;
    u32 row;

    if (g_ScenarioProgress != 0x2A) {
      return;
    }
    for (i = 0; i < 0x1E; i++) {
      row = i * 0x98;
      if (func_801ACE9C(*(u16*)(D_801468B4 + row)) == 0x308) {
        D_801468FF[row] = 0x24;
        *(u16*)(D_80146906 + row) = 0;
        break;
      }
    }
    setSharedFlagBit(D_8014686C, 0x11);
    D_80146875 = 0x20;
    return;
  }
  case 0x20:
    if (g_ScenarioProgress != 0x31) {
      return;
    }
    setFrontLocalMode(0);
    D_80146875 = 0x21;
    return;
  case 0x21:
    if (frontModeGateState != 0) {
      return;
    }
    D_8014832E = 0;
    startFrontendAction(0x65);
    D_80143BB0 = 2;
    D_80146875 = 0x22;
    return;
  case 0x22: {
    u8* phase = &D_80143BB0;

    if (*phase == 2) {
      return;
    }
    dispatchSceneHandler(1);
    *phase = 6;
    D_80146875 = 0x23;
    return;
  }
  case 0x23: {
    u8* phase = &D_80143BB0;

    if (*phase != 0) {
      return;
    }
    *phase = 1;
    D_80148660 = 1;
    D_80146875 = 0x24;
    return;
  }
  case 0x24:
    if (D_80143BB0 != 0) {
      return;
    }
    func_8019FA28(0xC6, 0x160000, 0x120000, 0x80);
    pendingEntryModeState = 0xFF;
    frontRequestKindState = 0xFF;
    D_80143F1F = 0xFF;
    D_801FE750 = 0;
    D_80146874 = 6;
    D_80146875 = 0;
    return;
  }
}
