#include "bof3/bof3.h"

/* @source 0x80143F00 @kind data */
extern u16 D_80143F00;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
/* @source 0x80144F28 @kind data */
extern u8 exeFlagBank;
/* @source 0x80144CA3 @kind data */
extern u8 D_80144CA3;
/* @source 0x80144D47 @kind data */
extern u8 D_80144D47;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x80146867 @kind data */
extern u8 D_80146867;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146872 @kind data */
extern s8 D_80146872;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* @source 0x8014832E @kind data */
extern u8 D_8014832E;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void func_801A78F8(void);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void func_801BE1B0(u32 arg0);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
void func_801C1E3C(s32 arg0);
void func_80161BBC(u32 arg0);
s32 func_80162D00(void);
void activateFrontendSelection(u8 arg0, s32 arg1, s32 arg2); /* @source 0x80161C20 */
void func_8014B87C(u16 countdown);
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */

/* @source 0x801F7AC8
 * @behavior Outer-state 1 handler of this overlay: it reads the shared route
 * halfword D_80143F00 afresh per arm and processes the zone arms 0x2D, 0x31,
 * 0x34, 0x41, 0x44, 0x45, 0x4E, 0x4F, 0x50 and 0x51, each gated by the shared
 * flag word D_8014686C through testSharedFlagBit and by the shared state bytes
 * D_80146866 and D_80145024. Zone 0x2D sets flag 0x3E and runs func_801A78F8
 * when bit 0x32 is set and bit 0x3E clear. Zone 0x31 resets the state bytes
 * and switches the masked front-end phase byte over cases 1, 2 and 6. Zone
 * 0x34 switches D_80146866 over six cases that clear progress, run
 * func_801C1E3C, clearSharedFlagBit on the flag bank or arm D_8014832E. Zone 0x41
 * selects primary state 0 or 9 through the 0xC and 0xD flag bits and clears
 * the shared state bytes. Zones 0x44, 0x45 and 0x4E select primary states and
 * substates through the flag bits, waiting on the scene loader with
 * func_80161BBC/func_80162D00/func_8014B87C and calling activateFrontendSelection,
 * queueFrontendCue, dispatchSceneHandler, func_801C1E3C and func_801BE1B0, with the
 * seven-case D_80146866 switch of zone 0x4E toggling the front-end bytes
 * D_80144CA3 and D_80144D47. Zone 0x4F clears the shared state bytes, zone
 * 0x50 waits on the loader after func_80161BBC(0x66), and zone 0x51 clears
 * the state bytes for D_80146866 1 or 2 and on 2 requests the front-end
 * context through func_801BFE34(0xC90000, 0xE0000, 0x15). Every exit stores 2
 * into D_80146872 so the overlay advances to its primary dispatcher; it takes
 * no arguments and returns nothing, and its 0x18-byte frame keeps $ra and $s0.
 *
 * Evidence: the address is word 1 of the three-word outer-state table at
 * 0x801FD5DC (callOuterStateHandler dispatches D_80146872 through it), and no
 * in-image jal targets 0x801F7AC8. The arm order, flag ids, zone constants and
 * clear tails follow the span bytes; the zone-chain spelling matches the exact
 * in-target siblings stateZoneLookupRequest (0x801FCD68) and
 * requestPrimaryWorldZone (0x801FC91C), the loader wait
 * func_80161BBC/func_80162D00/func_8014B87C matches the sibling scenario
 * statePendingWorldSetup, and the cleared-byte pointer locals
 * (D_80144D47/D_80144CA3 in the zone 0x4E switch and D_80146866 in zones 0x4F
 * and 0x51) reproduce the original address-register forms documented by the
 * exact sibling stateBitsSelectorContext (0x801F8850). The two switch tables
 * share the translation unit's single 0x34-byte .rodata section: the six-word
 * zone 0x34 table at 0x801F6C04 and the seven-word zone 0x4E table at
 * 0x801F6C1C, contiguous in the leading table data.
 *
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds 57 jal sites with no data blob; the
 * carve lever is ineligible because 0x801F7AC8 is one declared row ending at
 * the next declared entry 0x801F83EC; the clone lever is ineligible because a
 * masked and unmasked twin scan over all 396 extracted payloads under
 * out/binaries found no byte-identical twin for this span.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePendingWorldSetup(void) {
  if (D_80143F00 == 0x2D) {
    if (testSharedFlagBit(D_8014686C, 0x32) != 0 &&
        testSharedFlagBit(D_8014686C, 0x3E) == 0) {
      setSharedFlagBit(D_8014686C, 0x3E);
      func_801A78F8();
    }
  }
  if (D_80143F00 == 0x31) {
    if (testSharedFlagBit(D_8014686C, 9) != 0 &&
        testSharedFlagBit(D_8014686C, 0xA) == 0) {
      D_80146874 = 6;
      D_80146875 = 0;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      switch (D_80145024 & 0x7F) {
      case 2:
        func_801C1E3C(3);
        dispatchSceneHandler(5);
        func_801BE1B0(4);
        break;
      case 6:
        func_801C1E3C(3);
        dispatchSceneHandler(6);
        func_801BE1B0(4);
        break;
      case 1:
        func_801BE1B0(4);
        break;
      }
    }
  }
  if (D_80143F00 == 0x34) {
    if (testSharedFlagBit(D_8014686C, 9) == 0) {
      switch (D_80146866) {
      case 0:
        break;
      case 1:
        if (testSharedFlagBit(D_8014686C, 3) == 0) {
          g_ScenarioProgress = 0;
        }
        break;
      case 2:
        break;
      case 3:
        func_801C1E3C(0);
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        break;
      case 4:
        g_ScenarioProgress = 0;
        clearSharedFlagBit((u32)&exeFlagBank, 0x26);
        break;
      case 5:
        D_8014832E = 0x1F;
        break;
      }
    }
  }
  if (D_80143F00 == 0x41) {
    if (testSharedFlagBit(D_8014686C, 0xC) == 0) {
      D_80146874 = 0;
      D_80146875 = 0;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
    } else if (testSharedFlagBit(D_8014686C, 0xD) == 0) {
      D_80146874 = 9;
      D_80146875 = 0;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
    }
  }
  if (D_80143F00 == 0x44) {
    switch (D_80146866) {
    case 0:
      break;
    case 1:
      if (testSharedFlagBit(D_8014686C, 1) == 0) {
        D_80146874 = 1;
        D_80146875 = 2;
      }
      break;
    }
  }
  if (D_80143F00 == 0x45) {
    if (D_80146866 == 0 && testSharedFlagBit(D_8014686C, 0x10) == 0) {
      func_80161BBC(1);
      while (func_80162D00() == 0) {
        func_8014B87C(1);
      }
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146874 = 9;
      D_80146875 = 0;
    }
  }
  if (D_80143F00 == 0x4E) {
    switch (D_80146866) {
    case 0:
      if (testSharedFlagBit(D_8014686C, 0x18) == 0) {
        func_80161BBC(0x4A);
        while (func_80162D00() == 0) {
          func_8014B87C(1);
        }
        activateFrontendSelection(0x4B, 0x64, 8);
        {
          u8* flags;
          flags = &D_80144D47;
          D_80146874 = 0xA;
          D_80146875 = 0;
          g_ScenarioProgress = 0;
          scenarioWindowState = 0;
          D_80146866 = 0;
          D_80146867 = 0;
          *flags &= 0xFE;
          D_80144CA3 |= 1;
        }
      }
      break;
    case 1:
      if (testSharedFlagBit(D_8014686C, 0x14) == 0) {
        D_80146874 = 0xA;
        D_80146875 = 4;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        queueFrontendCue(0x200);
      }
      break;
    case 2:
      if (testSharedFlagBit(D_8014686C, 0x18) == 0) {
        func_80161BBC(0x4A);
        while (func_80162D00() == 0) {
          func_8014B87C(1);
        }
        activateFrontendSelection(0x4B, 0x64, 8);
        D_80146874 = 0xA;
        D_80146875 = 0;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        dispatchSceneHandler(5);
        func_801BE1B0(0);
      }
      break;
    case 3:
      if (testSharedFlagBit(D_8014686C, 0x18) == 0) {
        func_80161BBC(0x4A);
        while (func_80162D00() == 0) {
          func_8014B87C(1);
        }
        activateFrontendSelection(0x4B, 0x64, 8);
        D_80146874 = 0xA;
        D_80146875 = 0;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        dispatchSceneHandler(6);
        func_801BE1B0(0);
      }
      break;
    case 4:
      if (testSharedFlagBit(D_8014686C, 0x14) == 0) {
        func_801C1E3C(2);
        D_80146874 = 0xA;
        D_80146875 = 4;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        queueFrontendCue(0x200);
        dispatchSceneHandler(7);
        {
          u8* flags;
          flags = &D_80144CA3;
          *flags &= 0xFE;
          D_80144D47 |= 1;
        }
        func_801BE1B0(4);
      }
      break;
    case 5:
      func_801C1E3C(2);
      D_80146874 = 0xD;
      D_80146875 = 6;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      queueFrontendCue(0x200);
      dispatchSceneHandler(7);
      {
        u8* flags;
        flags = &D_80144CA3;
        *flags &= 0xFE;
        D_80144D47 |= 1;
      }
      func_801BE1B0(0xF);
      break;
    case 6:
      func_801C1E3C(3);
      D_80146874 = 0xD;
      D_80146875 = 6;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      queueFrontendCue(0x200);
      dispatchSceneHandler(5);
      {
        u8* flags;
        flags = &D_80144D47;
        *flags &= 0xFE;
        D_80144CA3 |= 1;
      }
      func_801BE1B0(0x10);
      break;
    }
  }
  if (D_80143F00 == 0x4F) {
    u8* sub;
    sub = &D_80146866;
    if (*sub == 0 && testSharedFlagBit(D_8014686C, 0x1D) == 0) {
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      *sub = 0;
      D_80146867 = 0;
    }
  }
  if (D_80143F00 == 0x50) {
    switch (D_80146866) {
    case 0:
      break;
    case 1:
      if (testSharedFlagBit(D_8014686C, 0x2F) == 0) {
        func_80161BBC(0x66);
        while (func_80162D00() == 0) {
          func_8014B87C(1);
        }
      }
      break;
    }
  }
  if (D_80143F00 == 0x51) {
    u8* sub;
    sub = &D_80146866;
    switch (*sub) {
    case 1:
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      *sub = 0;
      D_80146867 = 0;
      break;
    case 2:
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      *sub = 0;
      D_80146867 = 0;
      func_801BFE34(0xC90000, 0xE0000, 0x15);
      break;
    }
  }
  D_80146872 = 2;
}
