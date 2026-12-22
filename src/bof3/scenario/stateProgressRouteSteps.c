#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD */
extern u8 frontEntryValueTable[]; /* @source 0x80143FD1 */
extern u8 entryOriginXTable[]; /* @source 0x8014402C */
extern u8 entryOriginYTable[]; /* @source 0x80144030 */
extern u8 entryOriginZTable[]; /* @source 0x80144034 */
extern u8 recordGameModeTable; /* @source 0x80145E98 */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern s32 sharedPositionYState; /* @source 0x80145EC8 */
extern u8 D_80145FD0;
extern u16 D_80146258;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146872;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 slotPanelFlagTable; /* @source 0x80146889 */
extern u8 D_801468FF;
extern u8 D_80146921;
extern u8 D_80146997;
extern u8 D_8014832E;
extern u32 renderPairXState; /* @source 0x80149308 */
extern u32 D_8014930C;
extern s16 D_801492D8;
extern s16 D_801492DA;
extern s16 D_801492DC;
extern u8 D_801FEA70; /* @source 0x801FEA70 @kind data */
extern s32 effectSlotPairState; /* @source 0x801FEA74 @kind data */
extern s32 D_801FEA78; /* @source 0x801FEA78 @kind data */
extern u8 g_ScenarioProgress;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit();
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_80154FD8(u32 arg0);
void func_80153DE8(void);
void startFrontendSession(void); /* @source 0x8015C088 */
void dispatchSceneHandler(u32 arg0); /* @source 0x801C1DF0 */
void func_801BE1B0(u32 arg0);
s32 findFreeRecord(void);
void func_801A4BC0(u32 arg0, u32 arg1, u32 arg2);
void func_80161BBC(u32 arg0);
s32 func_80162D00(void);
void func_8014B87C(u16 countdown);

/* @source 0x801FA3E4
 * @behavior Entry 1 of the overlay progress chain table at 0x801FE964 that
 * callProgressHandler indexes with the signed byte D_80146872, following
 * stateProgressEnter at entry 0; it takes no arguments and returns nothing,
 * and every completed path finishes by storing 2 in D_80146872. On route word
 * D_80143F00 = 0 it runs, only when byte frontSideRouteState is 0 and flag 0xA is
 * clear, setSharedFlagBit(D_8014686C, 0xA), dispatchSceneHandler(3) and func_801BE1B0(5).
 * On route word 1 it runs, when frontSideRouteState reads 2 and flag 6 is clear,
 * startFrontendSession(), func_801BE1B0(3), stores 0x518000/0x1E8000 into both the
 * renderPairXState/D_8014930C and D_801468FF context cells through sampleMapHeight and
 * func_80154FD8, then func_80153DE8(), writes D_801468FF = 0xD, D_80146997 =
 * 0xE, slotPanelFlagTable = D_80146921 = D_80146874 = 4 and D_80146875 = 0xA. On route
 * word 2 it requires flags 6 set and 7 clear, claims an object index through
 * findFreeRecord, publishes it at scratchpad 0x1F800000, stores -0x23C in
 * D_801492D8 and, unless the index reads 0xFF, seeds that row of the
 * 0x74-byte table at recordTable (+0 = 1, +5 = 0x13, word -0x302 at +0x64,
 * signed D_801492DA at +0x68, signed D_801492DC at +0x6C and byte 0xFF at +9)
 * reading the published index back from scratchpad for each cell. On route word
 * 3 it runs dispatchSceneHandler(3) and sets bit 6 of D_80145FD0 when flag 0xE is
 * clear. On route word 0xC it requires flags 0xC clear and 0xB set, runs
 * startFrontendSession(), clears D_8014832E, sets D_80146874 = 8 and D_80146875 = 0,
 * and copies recordGameModeTable into D_801FEA70 and the sharedPositionXState/sharedPositionYState pair
 * into effectSlotPairState/D_801FEA78. On route word 0xF it requires flags 0xE
 * set and 0xF clear, runs startFrontendSession(), sets D_80146874 = 9, clears
 * D_80146875 and progress, and runs dispatchSceneHandler(4) and func_801BE1B0(0xA).
 * On route word 0x12, when flag 0x17 is clear, it calls func_801A4BC0(0x1A + i,
 * 0x18, 0x10) for the eleven unsigned indices i = 0..10. On route word 0x15
 * with frontSideRouteState = 0 it clears D_80146867, and when flag 0xF is set: on clear
 * flag 0x11 runs func_80161BBC(0x74), polls func_80162D00() while zero through
 * func_8014B87C(1), runs func_801BE1B0(0), loads 0x298000/0xD0000 through the
 * vector pair and sampleMapHeight/func_80154FD8, runs func_80153DE8() and sets
 * flag 0x11; then, with flag 0x13 set and flag 0x14 clear, runs startFrontendSession()
 * and func_801BE1B0(2), loads 0xA8000/0x140000 through the same vector pair,
 * runs func_80153DE8(), sets flag 0x14 and leaves D_80146874 and D_80146875
 * both at 0xA. On route word 0x20 it handles frontSideRouteState = 5 (clear flag 0,
 * startFrontendSession(), D_8014832E = 0, func_801BE1B0(0), D_80146874 = 1,
 * D_80146875 = 0, frontStepCountdownState = 0x96), frontSideRouteState = 1 (clear flag 0 runs
 * func_801BE1B0(1) and D_8014832E = 0x1F; otherwise clear flag 1 runs
 * dispatchSceneHandler(1), func_801BE1B0(2) and D_8014832E = 0) and frontSideRouteState = 0
 * (clear flag 2 runs dispatchSceneHandler(2), func_801BE1B0(3),
 * setSharedFlagBit(D_8014686C, 2) and clears bit 5 of D_80146258).
 * Name evidence: follows the accepted exact sibling stateProgressEnter at
 * 0x801FA2D0 (previous outer table entry, same D_80146872 progress byte and
 * dispatchSceneHandler/setSharedFlagBit helper family) and the route-word shapes of
 * advanceScenarioStateEvents; all stored constants are this span's own
 * immediates. The one call at 0x801FA9CC passes three argument registers to
 * setSharedFlagBit (D_8014686C twice and 0x14), so the source keeps the old-style
 * declaration that admits both the two-argument and this three-argument call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateProgressRouteSteps(void) {
  u8 object_index;
  u8* scratch;
  u8 i;
  u8* field;

  if (D_80143F00 == 0) {
    if (frontSideRouteState == 0) {
      if (testSharedFlagBit(D_8014686C, 0xa) == 0) {
        setSharedFlagBit(D_8014686C, 0xa);
        dispatchSceneHandler(3);
        func_801BE1B0(5);
      }
    }
  }

  if (D_80143F00 == 1) {
    if (frontSideRouteState == 2 && testSharedFlagBit(D_8014686C, 6) == 0) {
      startFrontendSession();
      func_801BE1B0(3);
      {
        u32* context_x = &renderPairXState;
        *context_x = 0x518000;
      }
      {
        u32* context_y = &D_8014930C;
        *context_y = 0x1e8000;
      }
      func_80154FD8((s16)sampleMapHeight(renderPairXState, D_8014930C));
      func_80153DE8();
      slotPanelFlagTable = 4;
      D_801468FF = 0xd;
      D_80146997 = 0xe;
      D_80146921 = 4;
      D_80146874 = 4;
      D_80146875 = 0xa;
    }
  }

  if (D_80143F00 == 2) {
    if (testSharedFlagBit(D_8014686C, 6) != 0 &&
        testSharedFlagBit(D_8014686C, 7) == 0) {
      object_index = findFreeRecord();
      scratch = &scratchpadTypeFlagsTable;
      *scratch = object_index;
      D_801492D8 = -0x23c;
      if (object_index != 0xffu) {
        recordTable[(u32)object_index * 0x74u] = 1;
        frontEntryHandlerState[(u32)*scratch * 0x74u] = 0x13;
        *(s32*)(entryOriginXTable + (u32)*scratch * 0x74u) = -0x302;
        *(s32*)(entryOriginYTable + (u32)*scratch * 0x74u) = (s32)D_801492DA;
        *(s32*)(entryOriginZTable + (u32)*scratch * 0x74u) = (s32)D_801492DC;
        frontEntryValueTable[(u32)*scratch * 0x74u] = 0xff;
      }
    }
  }

  if (D_80143F00 == 3) {
    if (testSharedFlagBit(D_8014686C, 0xe) == 0) {
      dispatchSceneHandler(3);
      field = &D_80145FD0;
      *field = *field | 0x40;
    }
  }

  if (D_80143F00 == 0xc) {
    if (testSharedFlagBit(D_8014686C, 0xc) == 0 &&
        testSharedFlagBit(D_8014686C, 0xb) != 0) {
      startFrontendSession();
      D_8014832E = 0;
      D_80146874 = 8;
      D_80146875 = 0;
      D_801FEA70 = recordGameModeTable;
      effectSlotPairState = sharedPositionXState;
      D_801FEA78 = sharedPositionYState;
    }
  }

  if (D_80143F00 == 0xf) {
    if (testSharedFlagBit(D_8014686C, 0xe) != 0 &&
        testSharedFlagBit(D_8014686C, 0xf) == 0) {
      startFrontendSession();
      g_ScenarioProgress = 0;
      D_80146874 = 9;
      D_80146875 = 0;
      dispatchSceneHandler(4);
      func_801BE1B0(0xa);
    }
  }

  if (D_80143F00 == 0x12) {
    if (testSharedFlagBit(D_8014686C, 0x17) == 0) {
      i = 0;
      do {
        func_801A4BC0((u32)i + 0x1a, 0x18, 0x10);
        i++;
      } while (i < 0xb);
    }
  }

  if (D_80143F00 == 0x15) {
    if (frontSideRouteState == 0) {
      D_80146867 = 0;
      if (testSharedFlagBit(D_8014686C, 0xf) != 0) {
        if (testSharedFlagBit(D_8014686C, 0x11) == 0) {
          func_80161BBC(0x74);
          while (func_80162D00() == 0) {
            func_8014B87C(1);
          }

          func_801BE1B0(0);
          {
            u32* context_x = &renderPairXState;
            *context_x = 0x298000;
          }
          {
            u32* context_y = &D_8014930C;
            *context_y = 0xd0000;
          }
          func_80154FD8((s16)sampleMapHeight(renderPairXState, D_8014930C));
          func_80153DE8();
          setSharedFlagBit(D_8014686C, 0x11);
        }

        if (testSharedFlagBit(D_8014686C, 0x13) != 0 &&
            testSharedFlagBit(D_8014686C, 0x14) == 0) {
          startFrontendSession();
          func_801BE1B0(2);
          {
            u32* context_x = &renderPairXState;
            *context_x = 0xa8000;
          }
          {
            u32* context_y = &D_8014930C;
            *context_y = 0x140000;
          }
          func_80154FD8((s16)sampleMapHeight(renderPairXState, D_8014930C));
          func_80153DE8();
          setSharedFlagBit(D_8014686C, D_8014686C, 0x14);
          D_80146874 = 0xa;
          D_80146875 = 0xa;
        }
      }
    }
  }

  if (D_80143F00 == 0x20) {
    if (frontSideRouteState == 5) {
      if (testSharedFlagBit(D_8014686C, 0) == 0) {
        startFrontendSession();
        D_8014832E = 0;
        func_801BE1B0(0);
        D_80146874 = 1;
        D_80146875 = 0;
        frontStepCountdownState = 0x96;
      }
    }

    if (frontSideRouteState == 1) {
      if (testSharedFlagBit(D_8014686C, 0) == 0) {
        func_801BE1B0(1);
        D_8014832E = 0x1f;
      } else if (testSharedFlagBit(D_8014686C, 1) == 0) {
        dispatchSceneHandler(1);
        func_801BE1B0(2);
        D_8014832E = 0;
      }
    }

    if (frontSideRouteState == 0) {
      if (testSharedFlagBit(D_8014686C, 2) == 0) {
        dispatchSceneHandler(2);
        func_801BE1B0(3);
        setSharedFlagBit(D_8014686C, 2);
        D_80146258 &= 0xffdfu;
      }
    }
  }

  D_80146872 = 2;
}
