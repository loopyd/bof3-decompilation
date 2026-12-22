#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u8 D_80143BB0;
extern u8 D_80144F5A;
extern u8 recordGameModeTable;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 viewGateState;

/* Shared front-end action dispatcher of the main executable. */
void startFrontendAction(u32 arg0);
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end action helper of the main executable. */
void func_8015D404(u32 arg0, s32 arg1);
/* Shared front-end cue helper of the main executable. */
void queueFrontendCue(u32 arg0); /* @source 0x8015DF18 */
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C601C(u32 arg0);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C7A54(s32 arg0);
/* Target-local record seeders in this overlay. */
void publishBaseSeedFront(u8 step);
void seedChainRecord(u8 step);

/* @source 0x801FB868
 * @behavior Primary state 0x1A handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * thirty-one-word absolute case table at 0x801F7094, bounded by sltiu against
 * 0x1F, so sub-states 0 through 0x1E select a case and larger values return
 * through the single epilogue. Sub-state 0 queues queueFrontendCue(0x20B) and
 * advances to 1. Sub-state 1 increments the counter D_80146867 and, when it
 * reads 0x4B before the increment, runs func_801C601C(2), func_801BE1B0(0xF)
 * and advances to 2. Sub-state 2, on progress 0x27 and a clear viewGateState,
 * clears scenarioWindowState, D_80146866 and D_80146867, releases the overlay and
 * returns D_80146875 and D_80146874 to zero. Sub-state 5 sets progress 0x37,
 * runs func_801BE1B0 with mode 0x1A/0x10/0x19 when D_80144F5A reads 3/0/4 and
 * advances to 6. Sub-state 6, on progress 0x39, calls publishBaseSeedFront(0x92),
 * advances to 7 and sets progress 0x3A. Sub-state 7, on progress 0x3C, sets flag
 * 0x2F of D_8014686C, clears scenarioWindowState, D_80146866 and D_80146867, releases the
 * overlay and clears D_80146875 and D_80146874. Sub-state 11, while
 * D_80143BB0 differs from 2, releases the overlay and clears D_80146875 and
 * D_80146874. Sub-state 15 dispatches action 0x7F, arms D_80143BB0 with 2 and
 * advances to 0xB. Sub-state 20 runs seedChainRecord(0x99), func_8015D404(0, 0),
 * sets progress 0x41, runs func_801BE1B0(0x11) and func_801C601C(3), then
 * advances to 0x15. Sub-state 21, on progress 0x47, runs
 * func_801BFE34(0x400000, 0x278000, 0xF) and func_801C7A54(0xF), then advances to
 * 0x18. Sub-state 24, on progress 0x4B, sets flag 0x30, clears scenarioWindowState,
 * D_80146866 and D_80146867, releases the overlay and clears D_80146875 and
 * D_80146874. Sub-state 25 switches the shared selector recordGameModeTable through eight
 * cases: cases 0, 1, 2, 3 and 7 run func_801BE1B0 with mode 0x16, 0x14, 0x17,
 * 0x13 and 0x15 respectively and advance to 0x1A, while cases 4, 5 and 6 and any
 * larger value return through the epilogue. Sub-state 26, on progress 0x51, sets
 * flag 0x32, clears scenarioWindowState, D_80146866 and D_80146867, releases the overlay
 * and clears D_80146875 and D_80146874. Sub-state 30 increments the counter
 * D_80146867 and, when it reaches 0x10, clears it together with D_80146875 and
 * D_80146874. It takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0. The span is a complete function with its own prologue and
 * one jr $ra, holds no byte-identical copy in the payload set, and was written
 * directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSeedPublishSubstates(void) {
  switch (D_80146875) {
  case 0:
    queueFrontendCue(0x20B);
    D_80146875 = 1;
    break;
  case 1: {
    u8 *counter = &D_80146867;

    if (*counter == 0x4B) {
      func_801C601C(2);
      func_801BE1B0(0xF);
      D_80146875 = 2;
    }
    *counter = *counter + 1;
    break;
  }
  case 2:
    if (g_ScenarioProgress == 0x27) {
      if (viewGateState == 0) {
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        releaseFrontendOverlay();
        D_80146875 = 0;
        D_80146874 = 0;
      }
    }
    break;
  case 3:
  case 4:
    break;
  case 5:
    g_ScenarioProgress = 0x37;
    switch (D_80144F5A) {
    case 3:
      func_801BE1B0(0x1A);
      break;
    case 0:
      func_801BE1B0(0x10);
      break;
    case 4:
      func_801BE1B0(0x19);
      break;
    }
    D_80146875 = 6;
    break;
  case 6: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress == 0x39) {
      publishBaseSeedFront(0x92);
      D_80146875 = 7;
      *progress = 0x3A;
    }
    break;
  }
  case 7:
    if (g_ScenarioProgress == 0x3C) {
      setSharedFlagBit(D_8014686C, 0x2F);
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 8:
  case 9:
  case 10:
    break;
  case 15:
    startFrontendAction(0x7F);
    D_80143BB0 = 2;
    D_80146875 = 0xB;
    break;
  case 11:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 12:
  case 13:
  case 14:
    break;
  case 16:
  case 17:
  case 18:
  case 19:
    break;
  case 20:
    seedChainRecord(0x99);
    func_8015D404(0, 0);
    g_ScenarioProgress = 0x41;
    func_801BE1B0(0x11);
    func_801C601C(3);
    D_80146875 = 0x15;
    break;
  case 21:
    if (g_ScenarioProgress == 0x47) {
      func_801BFE34(0x400000, 0x278000, 0xF);
      func_801C7A54(0xF);
      D_80146875 = 0x18;
    }
    break;
  case 22:
  case 23:
    break;
  case 24:
    if (g_ScenarioProgress == 0x4B) {
      setSharedFlagBit(D_8014686C, 0x30);
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 25:
    switch (recordGameModeTable) {
    case 0:
      func_801BE1B0(0x16);
      D_80146875 = 0x1A;
      break;
    case 1:
      func_801BE1B0(0x14);
      D_80146875 = 0x1A;
      break;
    case 2:
      func_801BE1B0(0x17);
      D_80146875 = 0x1A;
      break;
    case 3:
      func_801BE1B0(0x13);
      D_80146875 = 0x1A;
      break;
    case 7:
      func_801BE1B0(0x15);
      D_80146875 = 0x1A;
      break;
    }
    break;
  case 26:
    if (g_ScenarioProgress == 0x51) {
      setSharedFlagBit(D_8014686C, 0x32);
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 27:
  case 28:
  case 29:
    break;
  case 30: {
    u8 *counter = &D_80146867;

    *counter = *counter + 1;
    if (*counter >= 0x10) {
      *counter = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  }
}
