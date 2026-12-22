#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u8 D_80143BB0;
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD @kind data */
extern u8 frontEntryValueTable[]; /* @source 0x80143FD1 @kind data */
extern u8 entryOriginXTable[]; /* @source 0x8014402C @kind data */
extern u8 entryOriginYTable[]; /* @source 0x80144030 @kind data */
extern u8 entryOriginZTable[]; /* @source 0x80144034 @kind data */
extern u8 frontSelectionState; /* @source 0x80145029 @kind data */
extern s32 sharedPositionXState;
extern s32 sharedPositionYState;
extern u16 D_80146258;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern u16 D_801490A8;
extern s16 D_801492DA;
extern s32 renderPairXState; /* @source 0x80149308 @kind data */
extern s32 D_8014930C;
extern u8 g_ScenarioProgress;

u8* claimEntryReturnRow(u8 state);
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 @kind function */
void releaseFrontendOverlay(void); /* @source 0x8015C058 @kind function */
void startFrontendAction(s32 action_id); /* @source 0x80150224 @kind function */
void func_801C1E3C(s32 arg0);
void func_801BE1B0(s32 arg0);
extern s32 sampleMapHeight(s32 x, s32 y);
void func_801BFE34(s32 arg0, s32 arg1, s32 arg2);
void func_801C7A54(s32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void triggerFrontendSelectionCue(u8 arg0, s32 arg1, s32 arg2); /* @source 0x80161CD0 @kind function */
void func_80161D20(u8 arg0);
void func_80153DE8(void);
void func_801A78F8(void);
void queueFrontendCue(u32 cue); /* @source 0x8015DF18 @kind function */
void seedActiveTableRecords(void);
void stateSignedStepAdvance(void);

/* @source 0x801FC2D0
 * @behavior Overlay primary-state handler switching the shared sub-state byte
 * D_80146875 over forty cases. State 0 advances to 1 at progress 5 through
 * func_801C1E3C(0); state 1 clears flag mode 8, releases the overlay and clears
 * the progress and state bytes at progress 7; state 5 advances to 6 when
 * D_80143BB0 equals 2 and D_801490A8 equals that byte; state 6 clears bit 0x100
 * of D_80146258 and the state bytes when D_80143BB0 is not 2; state 10 queues
 * startFrontendAction(6), latches D_80143BB0 to 2 and advances to 0x0B; state 11 sets
 * func_801C1E3C(1) and func_801BE1B0(1) and advances to 0x0C when D_80143BB0
 * is not 2; state 12 at progress 3 claims row state 0, stores 0x160000 and
 * 0x3E0000 in its words 0x34 and 0x38, arms frontStepCountdownState with 0xC8 and advances
 * to 0x0D; state 13 claims row state 1 when frontStepCountdownState reads 0x88, decrements
 * that countdown while non-zero and otherwise advances g_ScenarioProgress and
 * sets state 0x0E; state 14 at progress 7 claims row 0 with words 0x34 =
 * 0x360000 and 0x38 = 0x410000, arms frontStepCountdownState with 0xA8 and advances to
 * 0x0F; state 15 decrements frontStepCountdownState, and on zero claims row state 2, seeds
 * words 0x0C = 0x270000, 0x10 = 0x410000, 0x34 = 0x390000, 0x38 = 0x410000 and
 * 0x3C = distance(0x270000, 0x410000) << 16, then arms countdown 8 and state
 * 0x10; states 16, 17, 24, 25 and 26 decrement frontStepCountdownState and on zero arm the
 * next state byte (17 also raises progress); state 18 at progress 0x13 raises
 * bit 0x80 of D_80146258, calls func_801BFE34 with the shared coordinate pair
 * and 0x1F, and func_801C7A54(0x1F); state 20 clears flag mode 9, plays
 * resolveFrontSelection(0x55, 0x258000, 0x410000, 0x82), sets frontRequestKindState to 5 and
 * pendingEntryModeState to 4 and advances to 0x15; state 21 at progress 0x14 claims a row
 * at scratchpadTypeFlagsTable with occupancy 1 and selector 0x46 and advances to 0x16; state
 * 22 at progress 0x15 claims row state 9 and seeds its words, clears byte 6
 * and queues queueFrontendCue(0x203) then queueFrontendCue(0x206), arming countdown
 * 0x78 and state 0x17; state 23 claims row 9 with byte 6 = 1 and its word
 * block, arms countdown 0x0A and state 0x18; states 27 and 29 clear
 * D_8014832E and advance through startFrontendAction and D_80143BB0 = 2; states 28
 * and 30 check D_80143BB0 and raise progress at 0x1D and 0x1F; state 31 queues
 * queueFrontendCue(0x202) and advances to 0x20; state 32 claims rows 3 and 4 with
 * words 0x34 = 0x258000 and 0x38 = 0x410000, arms countdown 0x70 and state
 * 0x21; state 33 claims rows 5 and 8 with those words, arms countdown 0x3C,
 * raises progress, sets state 0x22 and queues triggerFrontendSelectionCue; state 34 arms
 * countdown 0x96 and raises progress for state 0x23; state 35 claims rows 6 and
 * 7 with those words, arms countdown 0x3C and state 0x24; state 36 at progress
 * 0x25 claims a row at scratchpadTypeFlagsTable with selector 0x13, words 0x64 = -0x370,
 * 0x68 = D_801492DA, 0x6C = 0xB6 and byte 9 = 0xA8; state 37 at progress 0x26
 * claims a row with words 0x64 = -0x2AA, 0x68 = D_801492DA, 0x6C = 0x200 and
 * byte 9 = 0x1E; state 38 at progress 0x27 calls seedActiveTableRecords and re-arms
 * state 0x27; state 39 at progress 0x29 releases the overlay, clears progress
 * and both state bytes, calls func_801A78F8, plays resolveFrontSelection(0x20,
 * 0x900000, 0x550000, 3), sets pendingEntryModeState to 4, queues queueFrontendCue(0x20A)
 * and clears bit 0x80 of D_80146258. After the switch it calls
 * stateSignedStepAdvance once when D_80146875 is at least 0x20 and once more
 * when it is at least 0x27. It takes no arguments, returns nothing, and its
 * 0x30-byte frame keeps $ra and $s0-$s2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryStateSwitch(void) {
  u8 frameReservation[16];
  u8 index;

  switch (D_80146875) {
    case 0:
      if (g_ScenarioProgress == 5) {
        func_801C1E3C(0);
        D_80146875 = 1;
      }
      break;

    case 1: {
      u8* progress = &g_ScenarioProgress;

      if (*progress == 7) {
        setSharedFlagBit(D_8014686C, 8);
        releaseFrontendOverlay();
        *progress = 0;
        D_80146874 = 0;
        D_80146875 = 0;
      }
      break;
    }

    case 5: {
      u16 mode = D_80143BB0;

      if (mode == 2 && D_801490A8 == mode) {
        D_80146875 = 6;
      }
      break;
    }

    case 6:
      if (D_80143BB0 != 2) {
        D_80146874 = 0;
        D_80146875 = 0;
        D_80146258 &= 0xFEFF;
      }
      break;

    case 10:
      startFrontendAction(6);
      D_80143BB0 = 2;
      D_80146875 = 0xB;
      break;

    case 11:
      if (D_80143BB0 != 2) {
        func_801C1E3C(1);
        func_801BE1B0(1);
        D_80146875 = 0xC;
      }
      break;

    case 12:
      if (g_ScenarioProgress == 3) {
        u8* row = claimEntryReturnRow(0);
        *(s32*)(row + 0x34) = 0x160000;
        *(s32*)(row + 0x38) = 0x3E0000;
        frontStepCountdownState = 0xC8;
        D_80146875 = 0xD;
      }
      break;

    case 13: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown == 0x88) {
        claimEntryReturnRow(1);
      }
      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      {
        u8* progress = &g_ScenarioProgress;
        (*progress)++;
        D_80146875 = 0xE;
      }
      break;
    }

    case 14:
      if (g_ScenarioProgress == 7) {
        u8* row = claimEntryReturnRow(0);
        *(s32*)(row + 0x34) = 0x360000;
        *(s32*)(row + 0x38) = 0x410000;
        frontStepCountdownState = 0xA8;
        D_80146875 = 0xF;
      }
      break;

    case 15: {
      u8* row;
      u16* countdown = &frontStepCountdownState;

      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      row = claimEntryReturnRow(2);
      *(s32*)(row + 0x0C) = 0x270000;
      *(s32*)(row + 0x34) = 0x390000;
      *(s32*)(row + 0x38) = 0x410000;
      *(s32*)(row + 0x10) = 0x410000;
      *(s32*)(row + 0x3C) = sampleMapHeight(*(s32*)(row + 0x0C), 0x410000) << 16;
      *countdown = 8;
      D_80146875 = 0x10;
      break;
    }

    case 16: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      *countdown = 1;
      D_80146875 = 0x11;
      break;
    }

    case 17: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      {
        u8* progress = &g_ScenarioProgress;
        (*progress)++;
        D_80146875 = 0x12;
      }
      break;
    }

    case 18:
      if (g_ScenarioProgress == 0x13) {
        D_80146258 |= 0x80;
        func_801BFE34(sharedPositionXState, sharedPositionYState, 0x1F);
        func_801C7A54(0x1F);
        D_80146875 = 0x13;
      }
      break;

    case 20:
      setSharedFlagBit(D_8014686C, 9);
      resolveFrontSelection(0x55, 0x258000, 0x410000, 0x82);
      frontRequestKindState = 5;
      pendingEntryModeState = 4;
      D_80146875 = 0x15;
      break;

    case 21:
      if (g_ScenarioProgress == 0x14) {
        index = findFreeRecord();
        {
          u8* slot = &scratchpadTypeFlagsTable;
          *slot = index;
          if (index != 0xFF) {
            recordTable[(u32)index * 0x74u] = 1;
            frontEntryHandlerState[(u32)*slot * 0x74u] = 0x46;
            D_80146875 = 0x16;
          }
        }
      }
      break;

    case 22:
      if (g_ScenarioProgress == 0x15) {
        u8* row = claimEntryReturnRow(9);
        *(s32*)(row + 0x34) = 0x170000;
        row[6] = 0;
        *(s32*)(row + 0x38) = 0x3F0000;
        *(s32*)(row + 0x3C) = 0x5C00000;
        *(s32*)(row + 0x0C) = 0x10000;
        *(s32*)(row + 0x14) = 0xFFE00000;
        *(s32*)(row + 0x18) = 0x2D0000;
        *(s32*)(row + 0x10) = 0;
        *(s32*)(row + 0x1C) = 0x3F0000;
        *(s32*)(row + 0x20) = 0x3000000;
        queueFrontendCue(0x203);
        queueFrontendCue(0x206);
        frontStepCountdownState = 0x78;
        D_80146875 = 0x17;
      }
      break;

    case 23: {
      u8* row;
      u16* countdown = &frontStepCountdownState;

      if (*countdown == 0) {
        row = claimEntryReturnRow(9);
        row[6] = 1;
        *(s32*)(row + 0x34) = 0x2D0000;
        *(s32*)(row + 0x38) = 0x410000;
        *(s32*)(row + 0x3C) = 0x3000000;
        *(s32*)(row + 0x0C) = 0xFFFF0000;
        *(s32*)(row + 0x10) = 0;
        *(s32*)(row + 0x14) = 0;
        *(s32*)(row + 0x18) = 0x270000;
        *(s32*)(row + 0x1C) = 0x410000;
        *(s32*)(row + 0x20) = 0x3000000;
        *countdown = 0x0A;
        D_80146875 = 0x18;
      } else {
        *countdown = *countdown - 1;
      }
      break;
    }

    case 24: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      *countdown = 0x5A;
      {
        u8* progress = &g_ScenarioProgress;
        (*progress)++;
        D_80146875 = 0x19;
      }
      break;
    }

    case 25: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      *countdown = 0x10;
      D_80146875 = 0x1A;
      break;
    }

    case 26: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown == 0) {
        D_80146875 = 0x1B;
      } else {
        *countdown = *countdown - 1;
      }
      break;
    }

    case 27:
      if (g_ScenarioProgress == 0x1A) {
        D_8014832E = 0;
        func_80161D20(frontSelectionState);
        startFrontendAction(0x11);
        D_80143BB0 = 2;
        D_80146875 = 0x1C;
      }
      break;

    case 28:
      if (D_80143BB0 != 2) {
        renderPairXState = 0x258000;
        D_8014930C = 0x410000;
        func_80153DE8();
        {
          u8* progress = &g_ScenarioProgress;
          D_8014832E = 0x1F;
          (*progress)++;
          D_80146875 = 0x1D;
        }
      }
      break;

    case 29:
      if (g_ScenarioProgress == 0x1C) {
        D_8014832E = 0;
        startFrontendAction(0x12);
        D_80143BB0 = 2;
        D_80146875 = 0x1E;
      }
      break;

    case 30:
      if (D_80143BB0 != 2) {
        u8* progress = &g_ScenarioProgress;
        D_8014832E = 0x1F;
        (*progress)++;
        D_80146875 = 0x1F;
      }
      break;

    case 31:
      if (g_ScenarioProgress == 0x1E) {
        queueFrontendCue(0x202);
        D_80146875 = 0x20;
      }
      break;

    case 32:
      if (g_ScenarioProgress == 0x1F) {
        u8* row = claimEntryReturnRow(3);
        *(s32*)(row + 0x34) = 0x258000;
        *(s32*)(row + 0x38) = 0x410000;
        row = claimEntryReturnRow(4);
        *(s32*)(row + 0x34) = 0x258000;
        *(s32*)(row + 0x38) = 0x410000;
        frontStepCountdownState = 0x70;
        D_80146875 = 0x21;
      }
      break;

    case 33: {
      u8* row;
      u16* countdown = &frontStepCountdownState;

      if (*countdown != 0) {
        *countdown = *countdown - 1;
        break;
      }
      row = claimEntryReturnRow(5);
      *(s32*)(row + 0x34) = 0x258000;
      *(s32*)(row + 0x38) = 0x410000;
      row = claimEntryReturnRow(8);
      *(s32*)(row + 0x34) = 0x258000;
      *(s32*)(row + 0x38) = 0x410000;
      *countdown = 0x3C;
      {
        u8* progress = &g_ScenarioProgress;
        D_80146875 = 0x22;
        (*progress)++;
      }
      triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
      break;
    }

    case 34: {
      u16* countdown = &frontStepCountdownState;

      if (*countdown == 0) {
        D_80146875 = 0x23;
        {
          u8* progress = &g_ScenarioProgress;
          *countdown = 0x96;
          (*progress)++;
        }
      } else {
        *countdown = *countdown - 1;
      }
      break;
    }

    case 35: {
      u8* row;
      u16* countdown = &frontStepCountdownState;

      if (*countdown == 0) {
        row = claimEntryReturnRow(6);
        *(s32*)(row + 0x34) = 0x258000;
        *(s32*)(row + 0x38) = 0x410000;
        row = claimEntryReturnRow(7);
        *(s32*)(row + 0x34) = 0x258000;
        *(s32*)(row + 0x38) = 0x410000;
        *countdown = 0x3C;
        D_80146875 = 0x24;
      } else {
        *countdown = *countdown - 1;
      }
      break;
    }

    case 36: {
      if (g_ScenarioProgress == 0x25) {
        index = findFreeRecord();
        {
          u8* slot = &scratchpadTypeFlagsTable;
          *slot = index;
          if (index != 0xFF) {
            recordTable[(u32)index * 0x74u] = 1;
            frontEntryHandlerState[(u32)*slot * 0x74u] = 0x13;
            *(s32*)(entryOriginXTable + (u32)*slot * 0x74u) = -0x370;
            *(s32*)(entryOriginYTable + (u32)*slot * 0x74u) = D_801492DA;
            *(s32*)(entryOriginZTable + (u32)*slot * 0x74u) = 0xB6;
            frontEntryValueTable[(u32)*slot * 0x74u] = 0xA8;
            D_80146875 = 0x25;
          }
        }
      }
      break;
    }

    case 37: {
      if (g_ScenarioProgress == 0x26) {
        index = findFreeRecord();
        {
          u8* slot = &scratchpadTypeFlagsTable;
          *slot = index;
          if (index != 0xFF) {
            recordTable[(u32)index * 0x74u] = 1;
            frontEntryHandlerState[(u32)*slot * 0x74u] = 0x13;
            *(s32*)(entryOriginXTable + (u32)*slot * 0x74u) = -0x2AA;
            *(s32*)(entryOriginYTable + (u32)*slot * 0x74u) = D_801492DA;
            *(s32*)(entryOriginZTable + (u32)*slot * 0x74u) = 0x200;
            frontEntryValueTable[(u32)*slot * 0x74u] = 0x1E;
            D_80146875 = 0x26;
          }
        }
      }
      break;
    }

    case 38:
      if (g_ScenarioProgress == 0x27) {
        seedActiveTableRecords();
        D_80146875 = 0x27;
      }
      break;

    case 39: {
      u8* progress = &g_ScenarioProgress;

      if (*progress == 0x29) {
        releaseFrontendOverlay();
        *progress = 0;
        D_80146874 = 0;
        D_80146875 = 0;
        func_801A78F8();
        resolveFrontSelection(0x20, 0x900000, 0x550000, 3);
        pendingEntryModeState = 4;
        queueFrontendCue(0x20A);
        D_80146258 &= 0xFF7F;
      }
      break;
    }
  }

  {
    u8* state = &D_80146875;

    if (*state >= 0x20) {
      stateSignedStepAdvance();
    }
    if (*state >= 0x27) {
      stateSignedStepAdvance();
    }
  }
}
