#include "bof3/bof3.h"

/* Shared route/world halfword every scenario overlay tests before it runs a
 * world-specific arm; read with lhu once per arm.
 * @source 0x80143F00 @kind data */
extern u16 D_80143F00;

/* Shared scenario flag word the main-executable flag tester testSharedFlagBit
 * indexes for flag numbers.
 * @source 0x8014686C @kind unknown */
extern u32 D_8014686C;

/* Shared front-end progress byte of the main executable.
 * @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;

/* Shared main-RAM mode bytes cleared on the matched arms.
 * @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind unknown */
extern u8 D_80146866;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;

/* Shared primary state byte of the front-end state machine.
 * @source 0x80146874 @kind unknown */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the front-end state machine.
 * @source 0x80146875 @kind unknown */
extern u8 D_80146875;

/* Shared signed timer word of the main executable, read with lw; the 0x86 arm
 * requires it to be at most 0x2000000 under the signed comparison.
 * @source 0x80145ECC @kind data */
extern s32 sharedPositionDepthState;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendSession(void); /* @source 0x8015C088 */
void func_801A4BC0(s32 arg0, s32 arg1, s32 arg2);

/* @source 0x801FC890
 * @behavior Overlay per-frame work handler and entry 13 (the pointer word at
 * 0x801FD1AC) of the sixteen-word code-pointer run based at 0x801FD178 that
 * dispatchWorkStateHandler (0x801F7174) selects with the work object's
 * unsigned byte at offset 0x01 scaled by four, and entry 5 of the eight-word
 * run based at 0x801FD198 that dispatchWorkStateHandler2 (0x801F7BA8) selects
 * with the same byte: it is reached while that byte reads 13 in the first run
 * and 5 in the second. It takes the two words the dispatching frame left in
 * $a0 and $a1 as signed coordinate words and reads the shared route/world
 * halfword D_80143F00 once per arm. Four arms exist:
 * route 0x86 tests flag 1 of the shared flag word D_8014686C through
 * testSharedFlagBit: when the flag is clear it accepts the window
 * (u32)(x - 0x1F8000) <= 0x10000 and (u32)(y - 0x248000) <= 0x28000, and when
 * the flag is set it accepts the window (u32)(x - 0x2E0000) <= 0x18000 and
 * (u32)(y - 0x290000) <= 0x10000 only while the shared signed timer sharedPositionDepthState
 * is at most 0x2000000; every accepted route-0x86 arm runs startFrontendSession,
 * stores 0x0A or 0x21 in the sub-state byte D_80146875, clears
 * g_ScenarioProgress and the three mode bytes scenarioWindowState/D_80146866/D_80146867,
 * stores 9 in the primary state byte D_80146874, and the flag-clear arm also
 * queues four cell entries (0x2D,0x29), (0x2D,0x2A), (0x2E,0x29) and
 * (0x2E,0x2A) with size 0x70 through func_801A4BC0 and sets flag 1 of
 * D_8014686C through setSharedFlagBit before returning 1;
 * route 0x85 tests that flag 0x19 is clear and accepts
 * (u32)(x - 0x330000) <= 0x18000 and (u32)(y - 0x290000) <= 0x8000, arming
 * sub-state 0x0A and primary state 4 through startFrontendSession and clearing the
 * progress byte;
 * route 0x88 tests that flag 0x25 is set and flag 0x26 is clear with
 * x > 0x1B0000 and (u32)((y >> 16) - 7) < 5, arming sub-state 0x1B and
 * primary state 5 through startFrontendSession;
 * route 0xBC tests that flag 0x2B is clear and accepts up to three windows:
 * (u32)(x - 0x1C0000) <= 0x18000 with (u32)(y - 0x38000) <= 0x10000,
 * (u32)(x - 0x390000) <= 0x18000 with (u32)(y - 0x470000) <= 0x18000, or
 * (u32)(x - 0x368000) <= 0x8000 with (u32)(y - 0x3F0000) <= 0x8000; the first
 * two arm sub-state 5 and the third sub-state 0x0A, all three arming primary
 * state 7 through startFrontendSession and clearing the progress byte. Every
 * non-matching path returns 0 and writes no cell. The 0x20-byte frame keeps
 * $ra, $s0 and $s1.
 *
 * Name evidence: the body is the same work-byte handler role as the exact
 * sibling requestPrimaryWorldZone (0x801FC91C of emi/scenario/scena09/00),
 * which matched exact when this seed was written: both read D_80143F00 once
 * per arm, test D_8014686C through testSharedFlagBit, match fixed 16.16
 * coordinate windows and request the next primary state through startFrontendSession
 * and D_80146874/D_80146875; the four route constants, the windows and the
 * route-0x86 cell queue are this span's own words. Levers: the data lever is
 * ineligible because the span opens on its own prologue, ends on jr $ra and
 * holds no data blob; the carve lever is ineligible because 0x801FC890 is one
 * declared row ending at the next declared entry 0x801FCC54; the clone lever
 * is declined because a full payload scan of all 398 out/binaries files finds
 * no byte-identical copy of the 0x3C4-byte span.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestPrimaryWorldZone(s32 x, s32 y) {
  if (D_80143F00 == 0x86) {
    if (testSharedFlagBit(D_8014686C, 1) == 0) {
      if ((u32)(x - 0x1F8000) <= 0x10000 &&
          (u32)(y - 0x248000) <= 0x28000) {
        startFrontendSession();
        D_80146875 = 0x0A;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146874 = 9;
        func_801A4BC0(0x2D, 0x29, 0x70);
        func_801A4BC0(0x2D, 0x2A, 0x70);
        func_801A4BC0(0x2E, 0x29, 0x70);
        func_801A4BC0(0x2E, 0x2A, 0x70);
        setSharedFlagBit(D_8014686C, 1);
        return 1;
      }
    } else if (sharedPositionDepthState <= 0x2000000) {
      if ((u32)(x - 0x2E0000) <= 0x18000 &&
          (u32)(y - 0x290000) <= 0x10000) {
        startFrontendSession();
        D_80146875 = 0x21;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146874 = 9;
        return 1;
      }
    }
  }
  if (D_80143F00 == 0x85) {
    if (testSharedFlagBit(D_8014686C, 0x19) == 0 &&
        (u32)(x - 0x330000) <= 0x18000 &&
        (u32)(y - 0x290000) <= 0x8000) {
      startFrontendSession();
      D_80146875 = 0x0A;
      g_ScenarioProgress = 0;
      D_80146874 = 4;
      return 1;
    }
  }
  if (D_80143F00 == 0x88) {
    if (testSharedFlagBit(D_8014686C, 0x25) != 0 &&
        testSharedFlagBit(D_8014686C, 0x26) == 0 && x > 0x1B0000 &&
        (u32)((y >> 16) - 7) < 5) {
      startFrontendSession();
      D_80146874 = 5;
      D_80146875 = 0x1B;
      return 1;
    }
  }
  if (D_80143F00 == 0xBC) {
    if (testSharedFlagBit(D_8014686C, 0x2B) == 0) {
      if ((u32)(x - 0x1C0000) <= 0x18000 &&
          (u32)(y - 0x38000) <= 0x10000) {
        startFrontendSession();
        D_80146875 = 5;
        g_ScenarioProgress = 0;
        D_80146874 = 7;
        return 1;
      }
      if ((u32)(x - 0x390000) <= 0x18000 &&
          (u32)(y - 0x470000) <= 0x18000) {
        startFrontendSession();
        D_80146875 = 5;
        g_ScenarioProgress = 0;
        D_80146874 = 7;
        return 1;
      }
      if ((u32)(x - 0x368000) <= 0x8000 &&
          (u32)(y - 0x3F0000) <= 0x8000) {
        startFrontendSession();
        D_80146875 = 0x0A;
        g_ScenarioProgress = 0;
        D_80146874 = 7;
        return 1;
      }
    }
  }
  return 0;
}
