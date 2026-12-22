#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable;
extern u8 D_80143BB0;
extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[];
extern u8 frontEntryValueTable[];
extern u8 frontEntryStepTable[]; /* @source 0x80143FD4 */
extern u8 entryOriginXTable[];
extern u8 entryOriginYTable[];
extern u8 entryOriginZTable[];
extern u8 frontSelectionState;
extern u16 D_80146258;
extern u32 D_8014686C;
extern u8 sharedFrontFlagState; /* @source 0x80146871 */
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern s16 D_801492D8;
extern s16 D_801492DA;
extern s16 D_801492DC;
extern u16 D_8014932C;
extern u8 D_80149333;
extern u8 g_ScenarioProgress;

u8 findFreeRecord(void);
void startFrontendAction(s32 action_id);
void releaseFrontendOverlay(void);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_801BFE34(s32 arg0, s32 arg1, s32 arg2);
void func_801C7A54(s32 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
void queueFrontendCue(u32 cue);

/* @source 0x801FABD8
 * @behavior Overlay primary-state handler switching the shared sub-state byte
 * D_80146875 over twenty-nine entries. State 0 queues startFrontendAction(0x11), sets
 * D_80143BB0 to 2 and advances to 1. States 2 and 3, while D_80143BB0 is not 2,
 * release the overlay or run setFrontLocalMode(0) and advance to 4 (state 3 also
 * queues triggerFrontendSelectionCue at frontSelectionState unless that byte reads 0xFF). State 4, at
 * frontModeGateState zero, arms frontStepCountdownState with 0x1E, clears D_8014832E and advances to
 * 5; state 5 decrements frontStepCountdownState and on zero raises bit 0 of sharedFrontFlagState,
 * calls dispatchSceneHandler(0), plays resolveFrontSelection(0xAF, 0x240000, 0x1E0000, 0x81),
 * sets pendingEntryModeState and frontRequestKindState to 0xFF and advances to 6. States 6 and 7, at
 * frontModeGateState zero, arm or advance (6 sets D_8014832E=0x1F, calls
 * setFrontLocalMode(1) and advances to 7; 7 arms frontStepCountdownState=0x1E and advances to
 * 8). State 8 decrements frontStepCountdownState and on zero sets g_ScenarioProgress=1 and
 * advances to 9. States 9, 11, 13, 14, 19, 21 and 28 claim a free row at
 * scratchpadTypeFlagsTable when the progress byte matches their gate (3, 5, 0xB, 0xC, 0x22,
 * 0x45, 0x46 or unconditional for 28) and fill its occupancy and selector bytes
 * plus appropriate words from D_801492D8/DA/DC or literals before advancing
 * (state 8 advances to 0xA; state 9 to 0xA; state 11 to 0xC; state 13 arms
 * countdown 0x30 and advances to 0xE; state 14 sets selector 0x31, word 0x64 =
 * D_801492D8, words 0x68/0x6C = D_801492DA/DC, word 0x0C = -0x380, byte 9 =
 * 0x40 and advances to 0xF; state 19 sets selector 0x38 and advances to 0x14;
 * state 28 releases the overlay after queueFrontendCue(0x201) and clears
 * progress/state bytes and flag bit 0x08). State 10 at progress 4 with
 * D_80143BB0 not 2 queues activateFrontendSelection(0x60, 0x64, 8) and advances to 0xB;
 * state 12 at progress 0xA queues triggerFrontendSelectionCue(0x60, 0x64, 8) and
 * activateFrontendSelection(0x63, 0x64, 8) and advances to 0xD; state 15 at progress 0xD
 * calls setFrontLocalMode(0) and advances to 0x10; state 16, at frontModeGateState zero,
 * queues triggerFrontendSelectionCue(0x63, 0x64, 8) and advances to 0x11 with D_8014832E
 * cleared; state 17 at progress 0x12 calls setFrontLocalMode(1), sets D_8014832E to
 * 0x1F, arms D_801492D8 = -0x2AA, D_801492DC = 0x200, D_801492DA = 0,
 * D_8014932C = 0 and D_80149333 = 2 and re-arms state 0x12; state 18, at
 * frontModeGateState zero, raises progress and advances to 0x13; state 20 at progress
 * 0x45 queues queueFrontendCue(0x20C) and func_801BFE34(0x240000, 0x1C8000, 0x1D)
 * and advances to 0x1A; state 22 at frontModeGateState zero raises progress, calls
 * setFrontLocalMode(1) and advances to 0x19; state 26 at progress 0x46 calls
 * func_801C7A54(0x1D) and setSharedFlagBit(D_8014686C, 1) and advances to 0x1B.
 * Empty entries return immediately; its 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSceneStageSequence(void) {
  u8 index;

  switch (D_80146875) {
    case 0:
      startFrontendAction(0x11);
      D_80143BB0 = 2;
      D_80146875 = 1;
      break;

    case 2:
      if (D_80143BB0 == 2) {
        break;
      }
      releaseFrontendOverlay();
      D_80146874 = 0;
      D_80146875 = 0;
      break;

    case 3:
      if (D_80143BB0 == 2) {
        break;
      }
      setFrontLocalMode(0);
      if ((u8)frontSelectionState != 0xFF) {
        triggerFrontendSelectionCue((u8)frontSelectionState, 0x64, 8);
      }
      D_80146875 = 4;
      break;

    case 4:
      if (frontModeGateState == 0) {
        frontStepCountdownState = 0x1E;
        D_8014832E = 0;
        D_80146875 = 5;
      }
      break;

    case 5: {
      u16* timer;
      timer = &frontStepCountdownState;
      (*timer)--;
      if (*timer != 0) {
        break;
      }
      sharedFrontFlagState |= 1;
      dispatchSceneHandler(0);
      resolveFrontSelection(0xAF, 0x240000, 0x1E0000, 0x81);
      pendingEntryModeState = 0xFF;
      frontRequestKindState = 0xFF;
      D_80146875 = 6;
      break;
    }

    case 6:
      if (frontModeGateState == 0) {
        D_8014832E = 0x1F;
        setFrontLocalMode(1);
        D_80146875 = 7;
      }
      break;

    case 7:
      if (frontModeGateState == 0) {
        frontStepCountdownState = 0x1E;
        D_80146875 = 8;
      }
      break;

    case 8: {
      u16* timer;
      timer = &frontStepCountdownState;
      (*timer)--;
      if (*timer != 0) {
        break;
      }
      g_ScenarioProgress = 1;
      D_80146875 = 9;
      break;
    }

    case 9: {
      u8* scratch_cell;
      if (g_ScenarioProgress == 3) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;
        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x13;
          *(s32*)(entryOriginXTable + (u32)(*scratch_cell) * 0x74u) = D_801492D8;
          *(s32*)(entryOriginYTable + (u32)(*scratch_cell) * 0x74u) = D_801492DA;
          *(s32*)(entryOriginZTable + (u32)(*scratch_cell) * 0x74u) = 0x31E;
          frontEntryValueTable[(u32)(*scratch_cell) * 0x74u] = 0xE0;
          D_80146875 = 0xA;
        }
      }
      break;
    }

    case 10:
      if (g_ScenarioProgress == 4 && D_80143BB0 != 2) {
        activateFrontendSelection(0x60, 0x64, 8);
        D_80146875 = 0xB;
      }
      break;

    case 11: {
      u8* scratch_cell;
      if (g_ScenarioProgress == 5) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;
        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x13;
          *(s32*)(entryOriginXTable + (u32)(*scratch_cell) * 0x74u) = D_801492D8;
          *(s32*)(entryOriginYTable + (u32)(*scratch_cell) * 0x74u) = D_801492DA;
          *(s32*)(entryOriginZTable + (u32)(*scratch_cell) * 0x74u) = 0x200;
          frontEntryValueTable[(u32)(*scratch_cell) * 0x74u] = 0x70;
          D_80146875 = 0xC;
        }
      }
      break;
    }

    case 12:
      if (g_ScenarioProgress == 0xA) {
        triggerFrontendSelectionCue(0x60, 0x64, 8);
        activateFrontendSelection(0x63, 0x64, 8);
        D_80146875 = 0xD;
      }
      break;

    case 13: {
      u8* scratch_cell;
      if (g_ScenarioProgress == 0xB) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;
        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x13;
          *(s32*)(entryOriginXTable + (u32)(*scratch_cell) * 0x74u) = -0x35A;
          *(s32*)(entryOriginYTable + (u32)(*scratch_cell) * 0x74u) = D_801492DA;
          *(s32*)(entryOriginZTable + (u32)(*scratch_cell) * 0x74u) = 0x48;
          frontEntryValueTable[(u32)(*scratch_cell) * 0x74u] = 0x30;
          frontStepCountdownState = 0x30;
          D_80146875 = 0xE;
        }
      }
      break;
    }

    case 14: {
      u8* scratch_cell;
      if (g_ScenarioProgress == 0xC) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;
        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x31;
          *(s32*)(entryOriginXTable + (u32)(*scratch_cell) * 0x74u) = D_801492D8;
          *(s32*)(entryOriginYTable + (u32)(*scratch_cell) * 0x74u) = D_801492DA;
          *(s32*)(entryOriginZTable + (u32)(*scratch_cell) * 0x74u) = D_801492DC;
          *(s32*)(frontEntryStepTable + (u32)(*scratch_cell) * 0x74u) = -0x380;
          frontEntryValueTable[(u32)(*scratch_cell) * 0x74u] = 0x40;
          D_80146875 = 0xF;
        }
      }
      break;
    }

    case 15:
      if (g_ScenarioProgress == 0xD) {
        setFrontLocalMode(0);
        D_80146875 = 0x10;
      }
      break;

    case 16:
      if (frontModeGateState == 0) {
        triggerFrontendSelectionCue(0x63, 0x64, 8);
        D_8014832E = 0;
        D_80146875 = 0x11;
      }
      break;

    case 17:
      if (g_ScenarioProgress == 0x12) {
        setFrontLocalMode(1);
        D_8014832E = 0x1F;
        D_801492D8 = -0x2AA;
        D_801492DC = 0x200;
        D_80149333 = 2;
        D_801492DA = 0;
        D_8014932C = 0;
        D_80146875 = 0x12;
      }
      break;

    case 18: {
      u8* progress_cell;
      if (frontModeGateState == 0) {
        progress_cell = &g_ScenarioProgress;
        (*progress_cell)++;
        D_80146875 = 0x13;
      }
      break;
    }

    case 19: {
      u8* scratch_cell;
      if (g_ScenarioProgress == 0x22) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;
        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x38;
          D_80146875 = 0x14;
        }
      }
      break;
    }

    case 21:
      setFrontLocalMode(0);
      D_80146875 = 0x16;
      break;

    case 22: {
      u8* progress_cell;
      if (frontModeGateState == 0) {
        progress_cell = &g_ScenarioProgress;
        (*progress_cell)++;
        setFrontLocalMode(1);
        D_80146875 = 0x19;
      }
      break;
    }

    case 25:
      if (g_ScenarioProgress == 0x45) {
        queueFrontendCue(0x20C);
        func_801BFE34(0x240000, 0x1C8000, 0x1D);
        D_80146875 = 0x1A;
      }
      break;

    case 26:
      if (g_ScenarioProgress == 0x46) {
        func_801C7A54(0x1D);
        setSharedFlagBit(D_8014686C, 1);
        D_80146875 = 0x1B;
      }
      break;

    case 28:
      queueFrontendCue(0x201);
      releaseFrontendOverlay();
      D_80146258 &= 0xFFF7;
      g_ScenarioProgress = 0;
      D_80146874 = 0;
      D_80146875 = 0;
      break;
  }
}
