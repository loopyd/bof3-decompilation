#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u16 D_80143F04;
extern u16 D_80146258;
extern u8 g_ScenarioProgress;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 sharedFrontFlagState; /* @source 0x80146871 */
extern s8 D_80146872;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;

/* Target-local scenario entry points in this overlay. */
void runSceneHandler(u8 index);
void stateSkillAfterAbility(s32 record_index);
/* Shared front-end helpers of the main executable. */
void func_8014B87C(u16 countdown);
void activateCellPrimitives(u32 arg0, u32 arg1); /* @source 0x8015507C */
void setSharedFlagBit(u32 arg0, s32 arg1);
void clearSharedFlagBit(u32 arg0, s32 arg1);
s32 testSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void startFrontendSession(void);
void func_8015D404(u32 arg0, s32 arg1);
void func_80161BBC(u32 arg0);
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
s32 func_80162D00(void);

/* @source 0x801F71FC
 * @behavior Chain slot 1 of the 31-word code-pointer run at 0x801FE288 that
 * callProgressChainHandler indexes with the signed chain byte D_80146872; at
 * the end it stores 2 in D_80146872 so the chain advances to the primary-state
 * dispatcher. The body is a sequence of independent event checks on the shared
 * event halfword D_80143F00. Event 0 stores 0x1F in D_8014832E when flag 0x37
 * of D_8014686C is clear and sets flag 3 when flag 0x19 is set. Event 3, once
 * flag 0x1D is set, runs runSceneHandler(1), stateSkillAfterAbility(3) and (4)
 * and clears progress, scenarioWindowState through D_80146867, D_80146875 and sets
 * D_80146874 to 0x15 when flag 0x1F is clear; when flag 0x20 is clear it calls
 * func_80161BBC(0xF), loops func_80162D00 until non-zero while calling
 * func_8014B87C(1), and clears progress and scenarioWindowState through D_80146867.
 * Event 5 switches D_80146866 through cases 0, 2, 4, 5 and 6, XORing D_80146258
 * with mask 0x7, setting D_80146875 to 3 and D_80146874 to 6, storing 0x1F in
 * D_8014832E, and on case 6 clearing progress, scenarioWindowState, D_80146867,
 * setting D_80146874 to 0x11 and flags 0x19 and 0x37 when flag 0x19 is clear. Event
 * 0xB clears D_8014832E, sets progress zero and D_80146875 to 0xA and
 * D_80146874 to 0x13 when flag 0x1D is clear. Event 0xD switches D_80146866:
 * case 0, once flags 0x1A set, 0x1B clear and frontSideRouteState equals 1, runs
 * startFrontendSession, clears progress, scenarioWindowState, D_80146866, D_80146867, sets
 * D_80146875 to 5 and D_80146874 to 0x12; case 1 arms D_8014832E with 0x1F.
 * Event 0xF, once flag 0 is clear, sets flag 0 of D_8014686C, sets bit 0 (mask 0x01) of
 * sharedFrontFlagState, raises mode bits 0x80, runs startFrontendSession, clears progress,
 * scenarioWindowState through D_80146867, D_80146875, sets D_80146874 to 2 and raises
 * mode bits 0x30. Events 0x12, 0x16, 0x17, 0x1D and 0x2D clear progress,
 * scenarioWindowState through D_80146867, D_80146875, D_80146874 and the halfword
 * frontStepCountdownState. Event 0x1A switches D_80146866: case 0 releases, clears progress
 * and scenarioWindowState through D_80146867; case 1 or 3, when flag 7 or 0xC of
 * D_8014686C is clear, clears progress, scenarioWindowState, D_80146867 and sets
 * D_80146875 to 4 or 0xF respectively. Event 0x1B switches D_80146866: case 0,
 * when flag 8 is clear, clears progress and scenarioWindowState through D_80146867 and
 * sets flag 8; case 2 arms D_8014832E with 0x1F; case 4 clears progress. Event
 * 0x1C switches D_80146866: case 0, when flag 0x15 is clear, clears progress,
 * scenarioWindowState through D_80146867, D_8014832E and D_80146875 and sets D_80146874
 * to 0x10; case 2 sets flag 0x16 of D_8014686C and calls activateCellPrimitives(0x27,
 * 0x15). Event 0x5A, when bit 0 (mask 0x01) of sharedFrontFlagState is set and flag 2
 * clear, sets flag 2, runs func_8015D404(0, 0), calls func_80161BBC(0x4D), loops
 * func_80162D00 until non-zero while calling func_8014B87C(1), then queues
 * activateFrontendSelection(0x4D, 0x64, 8). Event 0x10 clears progress, scenarioWindowState
 * through D_80146867, D_80146875, D_80146874 and frontStepCountdownState and, when bit 0 (mask 0x01) of
 * sharedFrontFlagState is set and D_80143F04 reads 0x5A, clears flag 2, runs
 * func_8015D404(0, 0), calls func_80161BBC(0x11), loops func_80162D00 until
 * non-zero while calling func_8014B87C(1), then queues activateFrontendSelection(0x11,
 * 0x64, 8). It takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0. The span is a complete function with its own prologue and
 * one jr $ra, holds no byte-identical copy in the payload set, and was written
 * directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runStartupEventHandlers(void) {
  u32 event;

  if (D_80143F00 == 0) {
    if (testSharedFlagBit(D_8014686C, 0x37) == 0) {
      D_8014832E = 0x1F;
    }
    if (testSharedFlagBit(D_8014686C, 0x19) != 0) {
      setSharedFlagBit(D_8014686C, 3);
    }
  }
  if (D_80143F00 == 3) {
    if (testSharedFlagBit(D_8014686C, 0x1D) != 0) {
      if (testSharedFlagBit(D_8014686C, 0x1F) == 0) {
        runSceneHandler(1);
        stateSkillAfterAbility(3);
        stateSkillAfterAbility(4);
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146874 = 0x15;
        D_80146875 = 0;
      }
      if (testSharedFlagBit(D_8014686C, 0x20) == 0) {
        func_80161BBC(0xF);
        while (func_80162D00() == 0) {
          func_8014B87C(1);
        }
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
      }
    }
  }
  if (D_80143F00 == 5) {
    switch (D_80146866) {
    case 0:
    case 1:
    case 3:
      break;
    case 2:
      D_80146258 ^= 7;
      break;
    case 5:
      D_8014832E = 0x1F;
      break;
    case 4:
      D_80146875 = 3;
      g_ScenarioProgress = 0;
      D_80146874 = 6;
      break;
    case 6:
      if (testSharedFlagBit(D_8014686C, 0x19) == 0) {
        D_8014832E = 0x1F;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146867 = 0;
        D_80146874 = 0x11;
        setSharedFlagBit(D_8014686C, 0x19);
        setSharedFlagBit(D_8014686C, 0x37);
      }
      break;
    }
  }
  if (D_80143F00 == 0xB) {
    if (testSharedFlagBit(D_8014686C, 0x1D) == 0) {
      D_80146874 = 0x13;
      D_8014832E = 0;
      g_ScenarioProgress = 0;
      D_80146875 = 0xA;
    }
  }
  if (D_80143F00 == 0xD) {
    u8 *mode = &D_80146866;

    switch (*mode) {
    case 0:
      if (testSharedFlagBit(D_8014686C, 0x1A) != 0 &&
          testSharedFlagBit(D_8014686C, 0x1B) == 0 &&
          frontSideRouteState == 1) {
        D_8014832E = 0;
        startFrontendSession();
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        *mode = 0;
        D_80146875 = 5;
        D_80146867 = 0;
        D_80146874 = 0x12;
      }
      break;
    case 1:
      D_8014832E = 0x1F;
      break;
    }
  }
  if (D_80143F00 == 0xF) {
    if (testSharedFlagBit(D_8014686C, 0) == 0) {
      u8 *flags;

      setSharedFlagBit(D_8014686C, 0);
      flags = &sharedFrontFlagState;
      *flags |= 1;
      D_80146258 |= 0x80;
      startFrontendSession();
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 2;
      D_80146258 |= 0x30;
    }
  }
  event = D_80143F00;
  if ((u16)event == 0x12 || (u32)(event - 0x16) < 2 ||
      (u16)event == 0x1D || (u16)event == 0x2D) {
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    frontStepCountdownState = 0;
  }
  if (D_80143F00 == 0x1A) {
    u8 *mode = &D_80146866;

    switch (*mode) {
    case 0:
      releaseFrontendOverlay();
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      *mode = 0;
      D_80146867 = 0;
      break;
    case 1:
      if (testSharedFlagBit(D_8014686C, 7) == 0) {
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146867 = 0;
        D_80146875 = 4;
      }
      break;
    case 3:
      if (testSharedFlagBit(D_8014686C, 0xC) == 0) {
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146867 = 0;
        D_80146875 = 0xF;
      }
      break;
    }
  }
  if (D_80143F00 == 0x1B) {
    switch (D_80146866) {
    case 1:
    case 3:
      break;
    case 0:
      if (testSharedFlagBit(D_8014686C, 8) == 0) {
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        setSharedFlagBit(D_8014686C, 8);
      }
      break;
    case 2:
      D_8014832E = 0x1F;
      break;
    case 4:
      g_ScenarioProgress = 0;
      break;
    }
  }
  if (D_80143F00 == 0x1C) {
    u8 *mode = &D_80146866;

    switch (*mode) {
    case 0:
      if (testSharedFlagBit(D_8014686C, 0x15) == 0) {
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        *mode = 0;
        D_80146867 = 0;
        D_8014832E = 0;
        D_80146875 = 0;
        D_80146874 = 0x10;
      }
      break;
    case 1:
      break;
    case 2:
      setSharedFlagBit(D_8014686C, 0x16);
      activateCellPrimitives(0x27, 0x15);
      break;
    }
  }
  if (D_80143F00 == 0x5A) {
    if ((sharedFrontFlagState & 1) != 0 && testSharedFlagBit(D_8014686C, 2) == 0) {
      setSharedFlagBit(D_8014686C, 2);
      func_8015D404(0, 0);
      func_80161BBC(0x4D);
      while (func_80162D00() == 0) {
        func_8014B87C(1);
      }
      activateFrontendSelection(0x4D, 0x64, 8);
    }
  }
  if (D_80143F00 == 0x10) {
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    frontStepCountdownState = 0;
    if ((sharedFrontFlagState & 1) != 0 && D_80143F04 == 0x5A) {
      clearSharedFlagBit(D_8014686C, 2);
      func_8015D404(0, 0);
      func_80161BBC(0x11);
      while (func_80162D00() == 0) {
        func_8014B87C(1);
      }
      activateFrontendSelection(0x11, 0x64, 8);
    }
  }
  D_80146872 = 2;
}
