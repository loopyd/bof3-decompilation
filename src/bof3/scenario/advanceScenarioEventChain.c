#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u8 D_80143F06;
extern u32 D_8014686C;
extern u8 D_80146872;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern s32 renderPairXState; /* @source 0x80149308 */
extern s32 D_8014930C;
extern u16 D_80146258;
extern u8 frontSelectionState; /* @source 0x80145029 */
extern s16 D_801492D8;
extern u16 D_801492DA;
extern u16 D_801492DC;
extern u16 D_8014932C;
extern u32 g_ScenarioProgress;

extern void func_801A4BC0(s32 arg0, s32 arg1, s32 arg2);
extern void func_80154FD8(u32 arg0);
extern void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
extern void startFrontendSession(void); /* @source 0x8015C088 */
extern void queueFrontendCue(s32 arg0); /* @source 0x8015DF18 */
extern void func_801BE1B0(s32 arg0);
extern void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
extern void func_801C1E3C(s32 arg0);
extern void func_801C601C(s32 arg0);

/* @source 0x801F8E00
 * @behavior Entry 1 of the overlay's three-pointer handler chain at
 * 0x801FCFD4 ({0x801F8DE4, 0x801F8E00, 0x801F92F4}) that the overlay state
 * dispatcher indexes with the signed shared state byte D_80146872, so no
 * in-image jal names it. It runs one pass of the shared event chain and always
 * closes by advancing D_80146872 to 2, the next chain entry. Every arm is
 * gated on the shared event halfword D_80143F00 and, where stated, the shared
 * mode byte frontSideRouteState and the flag-bit helper testSharedFlagBit on the shared
 * flag word D_8014686C: event 0x25, when bit 0x15 is clear, stores 0x1F in the
 * effect bank byte D_8014832E; event 0x26 queues func_801A4BC0(0xC, 0x1C, 0)
 * and (0xC, 0x1E, 0); event 0x27, when bit 3 is clear, clears the progress word
 * g_ScenarioProgress and that effect bank byte; event 0x29, when bit 3 is
 * clear, arms the countdown frontStepCountdownState with 0x3C, stores -0x344 in D_801492D8,
 * clears the progress word and D_801492DA, stores 0x10E in D_801492DC and runs
 * func_801BE1B0(0); event 0x2D, when bit 1 is set and bit 2 clear, runs
 * startFrontendSession, dispatchSceneHandler(0), clears the progress word, arms
 * func_80154FD8(0x1C0), stores 0x2BC in D_8014932C and runs func_801C601C(1),
 * and when bit 0x18 is set and bit 0x19 clear it runs startFrontendSession, stores
 * -0x2EC in D_801492D8 and 0x376 in D_801492DC, runs func_801C601C(2) and
 * stores 0x1F in the effect bank byte; event 0x32 clears the progress word;
 * event 0x38, with mode byte 1 and bit 0xF clear, raises flag bit 0xF through
 * setSharedFlagBit, clears the progress word and runs func_801BE1B0(0); event
 * 0x45, with the mode byte zero, either runs func_801BE1B0(3) and raises flag
 * bit 0x16 when that bit is clear, or (bit 0x16 set) with D_80143F06 equal to
 * 1 and bit 0x18 clear runs startFrontendSession, triggerFrontendSelectionCue(frontSelectionState, 0x64, 8),
 * activateFrontendSelection(0x14, 0, 8), raises bit 0x80 of D_80146258, runs
 * func_801BE1B0(5), raises flag bit 0x18 and sets the primary state byte
 * D_80146874 to 5 with the sub-state byte D_80146875 to 2; with the mode byte
 * 1 and flag bit 0x17 clear it runs func_801C1E3C(0), func_801BE1B0(4),
 * queueFrontendCue(0x201) and raises flag bit 0x17; event 0x47, when flag bit 0x1E
 * is clear, queues func_801A4BC0(0x19, 0x77/0x78/0x79, 0x50); event 0x63, when
 * flag bit 0x1B is clear, stores 0x1F in the effect bank byte for mode byte 2
 * and for mode byte 3 runs startFrontendSession, clears the progress word, stores
 * 0x58000 in renderPairXState and 0xB8000 in D_8014930C, runs func_801BE1B0(1),
 * clears the effect bank byte, raises flag bit 0x1B, arms the countdown with
 * 0x1E and sets both the primary state and sub-state bytes to 6. It takes no
 * arguments and returns nothing; its 0x18-byte frame only keeps $ra across the
 * calls.
 *
 * Matching note: the 0x32 arm writes the progress word through its fixed
 * address, `*PSX_PTR(u32, 0x80146864u)`, because that is the one arm the
 * original re-reads D_80143F00 after: the constant-address store is not
 * provably distinct from the symbol-addressed load, so the following 0x38 test
 * reloads it, where a plain `g_ScenarioProgress = 0;` store to the same word
 * left the loaded event live and cost 12 bytes; the six arms a call already
 * separates keep the named store.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceScenarioEventChain(void) {
  if (D_80143F00 == 0x25) {
    if (testSharedFlagBit(D_8014686C, 0x15) == 0) {
      D_8014832E = 0x1F;
    }
  }

  if (D_80143F00 == 0x26) {
    func_801A4BC0(0xC, 0x1C, 0);
    func_801A4BC0(0xC, 0x1E, 0);
  }

  if (D_80143F00 == 0x27) {
    if (testSharedFlagBit(D_8014686C, 3) == 0) {
      g_ScenarioProgress = 0;
      D_8014832E = 0;
    }
  }

  if (D_80143F00 == 0x29) {
    if (testSharedFlagBit(D_8014686C, 3) == 0) {
      frontStepCountdownState = 0x3C;
      D_801492D8 = -0x344;
      g_ScenarioProgress = 0;
      D_801492DA = 0;
      D_801492DC = 0x10E;
      func_801BE1B0(0);
    }
  }

  if (D_80143F00 == 0x2D) {
    if (testSharedFlagBit(D_8014686C, 1) != 0 &&
        testSharedFlagBit(D_8014686C, 2) == 0) {
      startFrontendSession();
      dispatchSceneHandler(0);
      g_ScenarioProgress = 0;
      func_80154FD8(0x1C0);
      D_8014932C = 0x2BC;
      func_801C601C(1);
    }
    if (testSharedFlagBit(D_8014686C, 0x18) != 0 &&
        testSharedFlagBit(D_8014686C, 0x19) == 0) {
      startFrontendSession();
      D_801492D8 = -0x2EC;
      D_801492DC = 0x376;
      func_801C601C(2);
      D_8014832E = 0x1F;
    }
  }

  if (D_80143F00 == 0x32) {
    *PSX_PTR(u32, 0x80146864u) = 0;
  }

  if (D_80143F00 == 0x38) {
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0xF) == 0) {
      setSharedFlagBit(D_8014686C, 0xF);
      g_ScenarioProgress = 0;
      func_801BE1B0(0);
    }
  }

  if (D_80143F00 == 0x45) {
    if (frontSideRouteState == 0) {
      if (testSharedFlagBit(D_8014686C, 0x16) == 0) {
        func_801BE1B0(3);
        setSharedFlagBit(D_8014686C, 0x16);
      } else if (D_80143F06 == 1 && testSharedFlagBit(D_8014686C, 0x18) == 0) {
        startFrontendSession();
        triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
        activateFrontendSelection(0x14, 0, 8);
        D_80146258 |= 0x80;
        func_801BE1B0(5);
        setSharedFlagBit(D_8014686C, 0x18);
        D_80146874 = 5;
        D_80146875 = 2;
      }
    }
    if (frontSideRouteState == 1) {
      if (testSharedFlagBit(D_8014686C, 0x17) == 0) {
        func_801C1E3C(0);
        func_801BE1B0(4);
        queueFrontendCue(0x201);
        setSharedFlagBit(D_8014686C, 0x17);
      }
    }
  }

  if (D_80143F00 == 0x47) {
    if (testSharedFlagBit(D_8014686C, 0x1E) == 0) {
      func_801A4BC0(0x19, 0x77, 0x50);
      func_801A4BC0(0x19, 0x78, 0x50);
      func_801A4BC0(0x19, 0x79, 0x50);
    }
  }

  if (D_80143F00 == 0x63) {
    if (testSharedFlagBit(D_8014686C, 0x1B) == 0) {
      if (frontSideRouteState == 2) {
        D_8014832E = 0x1F;
      }
      if (frontSideRouteState == 3) {
        startFrontendSession();
        g_ScenarioProgress = 0;
        renderPairXState = 0x58000;
        D_8014930C = 0xB8000;
        func_801BE1B0(1);
        D_8014832E = 0;
        setSharedFlagBit(D_8014686C, 0x1B);
        frontStepCountdownState = 0x1E;
        D_80146874 = 6;
        D_80146875 = 6;
      }
    }
  }

  D_80146872 = 2;
}
