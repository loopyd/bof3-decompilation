#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u16 D_80143F86;
extern u8 exeFlagBank[]; /* @source 0x80144F28 */
extern u8 frontSelectionState;
extern u16 D_80146258;
extern u8 D_80146872;
extern u8 D_80146874;
extern u8 D_80146875;
extern u32 D_8014686C;
extern u8 D_8014832E;
extern s32 renderPairXState;
extern s32 D_8014930C;
extern u8 D_80181EBA[];
extern u8 D_80181EBB[];
extern u8 g_ScenarioProgress;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void startFrontendSession(void); /* @source 0x8015C088 */
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void func_801A4BC0(s32 arg0, s32 arg1, s32 arg2);
void func_80154FD8(u32 arg0);
void func_80153DE8(void);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
void func_801BE1B0(s32 arg0);

/* @source 0x801FA6B4
 * @behavior Overlay primary-state handler entry 1 of the nine-entry run at
 * 0x801FDE1C. It processes the shared event halfword D_80143F00: event 0x35,
 * when mode 7 is clear, calls dispatchSceneHandler(1), func_801BE1B0(2), writes 0xD80
 * to D_80143F86 and calls func_80154FD8(0xD80). Event 0x4A, with frontSideRouteState
 * equal to 1 and mode 4 clear, clears mode 4, stores 0x5B8000 and 0x98000 into
 * renderPairXState and D_8014930C, calls func_80153DE8, func_801BE1B0(0), queues
 * func_8015D4F8 with the two 4-byte-stride table bytes at D_80181EBA/D_80181EBB
 * indexed by frontSelectionState and levels 0x64/0x20, and sets frontSelectionState to 1; for
 * every event other than 0x4A, when mode 4 is clear it calls clearSharedFlagBit with
 * modes 5 and 6. Event 0x55, when mode 8 is clear, runs startFrontendSession, clears
 * g_ScenarioProgress, calls func_801BE1B0(0) and arms D_80146874 to 6 with
 * D_80146875 cleared; it then branches on mode 9: when clear it queues
 * func_801A4BC0(0x25, 0x3D, 0x51) and (0x26, 0x3D, 0x51), otherwise it calls
 * func_80161FDC(0x254), loops func_80162D00 until non-zero while calling
 * func_8014B87C(1), and queues the same two calls with 0x50. Event 0x69 clears
 * mode 0x4F on exeFlagBank through setSharedFlagBit. Event 0xAF, with frontSideRouteState
 * equal to 1, branches on modes 0, 2 and 1: when mode 0 is clear it runs
 * startFrontendSession, clears g_ScenarioProgress, calls dispatchSceneHandler(0) and
 * func_801BE1B0(0), clears D_8014832E and arms D_80146874 to 1 with D_80146875
 * cleared; when mode 0 is set but mode 2 is clear and mode 1 is set it runs
 * startFrontendSession, stores 0x2D8000 and 0x5D0000 into renderPairXState/D_8014930C,
 * calls func_80153DE8 and func_801BE1B0(2), raises bit 8 of D_80146258 and arms
 * D_80146874 to 3 with D_80146875 cleared. Every path ends by storing 2 into
 * D_80146872. It takes no arguments, returns nothing, and its 0x18-byte frame
 * keeps $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceScenarioEvents(void) {
  u8* mode;

  if (D_80143F00 == 0x35) {
    if (testSharedFlagBit(D_8014686C, 7) == 0) {
      dispatchSceneHandler(1);
      func_801BE1B0(2);
      D_80143F86 = 0xD80;
      func_80154FD8(0xD80);
    }
  }

  if (D_80143F00 == 0x4A) {
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 4) == 0) {
      setSharedFlagBit(D_8014686C, 4);
      renderPairXState = 0x5B8000;
      D_8014930C = 0x98000;
      func_80153DE8();
      func_801BE1B0(0);
      mode = &frontSelectionState;
      func_8015D4F8(D_80181EBA[(s32)*mode << 2],
                    D_80181EBB[(s32)*mode << 2], 0x64, 0x20);
      *mode = 1;
    }
  } else {
    if (testSharedFlagBit(D_8014686C, 4) == 0) {
      clearSharedFlagBit(D_8014686C, 5);
      clearSharedFlagBit(D_8014686C, 6);
    }
  }

  if (D_80143F00 == 0x55) {
    if (testSharedFlagBit(D_8014686C, 8) == 0) {
      startFrontendSession();
      g_ScenarioProgress = 0;
      func_801BE1B0(0);
      D_80146874 = 6;
      D_80146875 = 0;
    }
    if (testSharedFlagBit(D_8014686C, 9) == 0) {
      func_801A4BC0(0x25, 0x3D, 0x51);
      func_801A4BC0(0x26, 0x3D, 0x51);
    } else {
      func_80161FDC(0x254);
      do {
        if (func_80162D00() != 0) {
          break;
        }
        func_8014B87C(1);
      } while (1);
      func_801A4BC0(0x25, 0x3D, 0x50);
      func_801A4BC0(0x26, 0x3D, 0x50);
    }
  }

  if (D_80143F00 == 0x69) {
    setSharedFlagBit((u32)exeFlagBank, 0x4F);
  }

  if (D_80143F00 == 0xAF) {
    if (frontSideRouteState == 1) {
      if (testSharedFlagBit(D_8014686C, 0) == 0) {
        startFrontendSession();
        g_ScenarioProgress = 0;
        dispatchSceneHandler(0);
        func_801BE1B0(0);
        D_8014832E = 0;
        D_80146874 = 1;
        D_80146875 = 0;
      } else if (testSharedFlagBit(D_8014686C, 2) == 0 &&
                 testSharedFlagBit(D_8014686C, 1) != 0) {
        startFrontendSession();
        renderPairXState = 0x2D8000;
        D_8014930C = 0x5D0000;
        func_80153DE8();
        func_801BE1B0(2);
        D_80146258 |= 8;
        D_80146874 = 3;
        D_80146875 = 0;
      }
    }
  }

  D_80146872 = 2;
}
