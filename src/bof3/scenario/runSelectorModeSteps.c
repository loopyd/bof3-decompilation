#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u8 D_80143BB0;
extern u8 D_80144F5A;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;

/* Shared front-end action dispatcher of the main executable. */
void startFrontendAction(u32 arg0);
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end cue helper of the main executable. */
void queueFrontendCue(u32 arg0); /* @source 0x8015DF18 */
/* Shared front-end predicate of the main executable. */
u32 func_8016663C(s32 arg0, s32 arg1);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);

/* @source 0x801FB36C
 * @behavior Primary state 0x18 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * twenty-one-word absolute case table at 0x801F6FF4, bounded by sltiu against
 * 0x15, so sub-states 0 through 0x14 select a case and larger values return
 * through the single epilogue. Sub-state 0 dispatches action 0x65, arms
 * D_80143BB0 with 2 and advances to 1. Sub-state 1, while D_80143BB0 differs
 * from 2, sets progress 1, runs func_801BE1B0 with mode 0x1C/0xC/0x1B when
 * D_80144F5A reads 3/0/4 and advances to 2. Sub-state 2, on progress 8 or 0xF,
 * checks the low byte of func_8016663C(0x32, 0): a non-zero result on progress
 * 8 clears scenarioWindowState, D_80146866 and D_80146867, releases the overlay, clears
 * D_80146875 and D_80146874, sets flags 0x24 and 0x25 of D_8014686C and queues
 * queueFrontendCue(0x106); otherwise progress 8 dispatches action 0x6D, arms
 * D_80143BB0 with 2 and advances to 3, and progress 0xF dispatches action 0x6C,
 * arms D_80143BB0 with 2 and advances to 4. Sub-states 3, 4 and 13, while
 * D_80143BB0 differs from 2, set progress 0x10, store 1 in scenarioWindowState, clear
 * D_80146866 and D_80146867, set flag 0x3A of D_8014686C, release the overlay and
 * clear D_80146875 and D_80146874. Sub-state 10 sets progress 1 and advances to
 * 0xC. Sub-state 12 repeats the sub-state 2 check with advance target 0xD.
 * Sub-state 20 repeats it while D_80143BB0 differs from 2, with advance target
 * 0xD. It takes no arguments and returns nothing; its 0x20-byte frame keeps $ra,
 * $s0 and $s1. The span is a complete function with its own prologue and one
 * jr $ra, holds no byte-identical copy in the payload set, and was written
 * directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSelectorModeSteps(void) {
  switch (D_80146875) {
  case 0:
    startFrontendAction(0x65);
    D_80143BB0 = 2;
    D_80146875 = 1;
    break;
  case 1:
    if (D_80143BB0 != 2) {
      g_ScenarioProgress = 1;
      switch (D_80144F5A) {
      case 3:
        func_801BE1B0(0x1C);
        break;
      case 0:
        func_801BE1B0(0xC);
        break;
      case 4:
        func_801BE1B0(0x1B);
        break;
      }
      D_80146875 = 2;
    }
    break;
  case 2: {
    u8 *progress = &g_ScenarioProgress;

    switch (*progress) {
    case 8:
      if ((u8)func_8016663C(0x32, 0) != 0) {
        *progress = 9;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        releaseFrontendOverlay();
        D_80146875 = 0;
        D_80146874 = 0;
        setSharedFlagBit(D_8014686C, 0x24);
        setSharedFlagBit(D_8014686C, 0x25);
        queueFrontendCue(0x106);
        break;
      }
      startFrontendAction(0x6D);
      D_80143BB0 = 2;
      D_80146875 = 3;
      break;
    case 0xF:
      startFrontendAction(0x6C);
      D_80143BB0 = 2;
      D_80146875 = 4;
      break;
    }
    break;
  }
  case 5:
  case 6:
  case 7:
  case 8:
  case 9:
    break;
  case 10:
    g_ScenarioProgress = 1;
    D_80146875 = 0xC;
    break;
  case 11:
    break;
  case 12: {
    u8 *progress = &g_ScenarioProgress;

    switch (*progress) {
    case 8:
      if ((u8)func_8016663C(0x32, 0) != 0) {
        *progress = 9;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        releaseFrontendOverlay();
        D_80146875 = 0;
        D_80146874 = 0;
        setSharedFlagBit(D_8014686C, 0x24);
        setSharedFlagBit(D_8014686C, 0x25);
        queueFrontendCue(0x106);
        break;
      }
      startFrontendAction(0x6D);
      D_80143BB0 = 2;
      D_80146875 = 0xD;
      break;
    case 0xF:
      startFrontendAction(0x6C);
      D_80143BB0 = 2;
      D_80146875 = 4;
      break;
    }
    break;
  }
  case 3:
  case 4:
  case 13:
    if (D_80143BB0 != 2) {
      g_ScenarioProgress = 0x10;
      scenarioWindowState = 1;
      D_80146866 = 0;
      D_80146867 = 0;
      setSharedFlagBit(D_8014686C, 0x3A);
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 14:
  case 15:
  case 16:
  case 17:
  case 18:
  case 19:
    break;
  case 20: {
    u8 *mode = &D_80143BB0;

    if (*mode != 2) {
      u8 *progress = &g_ScenarioProgress;

      switch (*progress) {
      case 8:
        if ((u8)func_8016663C(0x32, 0) != 0) {
          *progress = 9;
          scenarioWindowState = 0;
          D_80146866 = 0;
          D_80146867 = 0;
          releaseFrontendOverlay();
          D_80146875 = 0;
          D_80146874 = 0;
          setSharedFlagBit(D_8014686C, 0x24);
          setSharedFlagBit(D_8014686C, 0x25);
          queueFrontendCue(0x106);
          break;
        }
        startFrontendAction(0x6D);
        *mode = 2;
        D_80146875 = 0xD;
        break;
      case 0xF:
        startFrontendAction(0x6C);
        *mode = 2;
        D_80146875 = 4;
        break;
      }
    }
    break;
  }
  }
}
