#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u8 D_80143F1F;
extern u8 D_80146254;
extern u8 g_ScenarioProgress;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;

/* Shared scenario flag-word tester of the main executable. */
s32 testSharedFlagBit(u32 arg0, s32 arg1);
/* Shared front-end startup helper of the main executable. */
void startFrontendSession(void);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801FD780
 * @behavior Overlay event handler taking two packed event words in $a0 and
 * $a1 and returning 1 when it consumed the event and 0 otherwise. Event 3,
 * with flags 0x1F set and 0x20 clear, word 0 in 0x558000..0x568000 and word 1
 * in 0x1C0000..0x1D8000, runs startFrontendSession, stores 5 in D_80146875, clears
 * progress, scenarioWindowState, D_80146866, D_80146867, sets D_80146874 to 0x15,
 * clears D_8014832E and seeds resolveFrontSelection(3, 0x330000, 0x140000,
 * 0x81). Event 0xF, with flag 0x19 clear, word 1 above 0x510000 and word 0 in
 * 0x360000..0x378000, runs startFrontendSession and clears D_80146875 with
 * D_80146874 set to 5. Event 0x1A processes packed word pairs: when flag 0x32
 * is set and flag 7 clear, word 1 equal to 0x80000 and word 0 in
 * 0x340000..0x358000 clear D_80146866 and D_80146875, set D_80146874 to 8 and
 * seed resolveFrontSelection(0x1A, 0x70000, 0xD0000, 0x80); when flag 0x32,
 * 0x34 set and 0x35 clear with the same pair it stores 5 in D_80146875, clears
 * D_80146866, sets D_80146874 to 8, seeds the same selection with kind 0x81 and
 * writes 0x1F to D_80143F1F. Still on event 0x1A, with frontSideRouteState equal to 1,
 * flags 0x34 set and 0x35 clear, word 0 in 0x50000..0x90000 and word 1 above
 * 0xF0000, it runs startFrontendSession, sets D_80146875 to 6 and D_80146874 to 8.
 * With flag 7 set, flag 0x34 clear, word 1 in {0x320000, 0x328000} and word 0
 * in 0x1D0000..0x200000 it runs startFrontendSession, sets progress 0xA0, clears
 * D_80146875 and sets D_80146874 to 9. Word 0 in {0x350000, 0x358000} with
 * word 1 in 0x4C0000..0x4D8000 runs startFrontendSession and clears D_80146875 with
 * D_80146874 = 6; word 1 in {0x4C0000, 0x4C8000} with word 0 in
 * 0x250000..0x278000 runs startFrontendSession, stores 0xF in D_80146875, clears
 * progress, scenarioWindowState, D_80146866 and D_80146867 and sets D_80146874 to 0x19;
 * flag 0x2F clear with word 0 in 0x300000..0x320000 and word 1 in {0x2A0000,
 * 0x298000} runs startFrontendSession, stores 5 in D_80146875 and sets D_80146874 to
 * 0x1A. With flag 0x30 clear, word 0 in 0x310000..0x320000 and word 1 in
 * {0x250000, 0x248000} run startFrontendSession, store 0xF in D_80146875 and set
 * D_80146874 to 0x1A, while word 0 in {0x3B0000, 0x3B8000} and word 1 in
 * 0x260000..0x298000 run startFrontendSession, store 0x14 in D_80146875 and set
 * D_80146874 to 0x1A. With flag 0x24 clear and word 0 in {0x298000, 0x2A8000}
 * with word 1 in 0x500000..0x540000: when flag 0x25 is clear and scenarioWindowState is
 * 0 it runs startFrontendSession, clears progress, scenarioWindowState, D_80146866 and
 * D_80146867 and returns D_80146875 and D_80146874 to zero with D_80146874 set
 * to 0x18; when scenarioWindowState is 1 it runs startFrontendSession, sets progress 1, clears
 * scenarioWindowState, stores 0x14 in D_80146875, clears D_80146866 and D_80146867, sets
 * D_80146874 to 0x18 and calls func_801BE1B0(0xD). When flag 0x25 is set and
 * scenarioWindowState is 0 the same pair runs startFrontendSession, clears progress and
 * scenarioWindowState, stores 0xA in D_80146875, clears D_80146866 and D_80146867, sets
 * D_80146874 to 0x18 and calls func_801BE1B0(0xD); when scenarioWindowState is 1 it
 * follows the shared 0x14 arm. Event 0x1B requires word 0 in {0x278000,
 * 0x288000} with word 1 in 0x250000..0x278000 to run startFrontendSession and clear
 * D_80146875 with D_80146874 = 0x1B; D_80146254 equal to 2 with flag 0xF clear,
 * word 0 in 0x1B0000..0x1C8000 and word 1 = 0x1C8000 clears D_80146875 with
 * D_80146874 = 0xA; flag 0x10 clear with word 0 in 0x178000..0x188000 and word
 * 1 in 0x250000..0x278000 runs startFrontendSession, stores 5 in D_80146875, clears
 * progress and sets D_80146874 to 0xA; flag 0x11 clear with word 0 in
 * 0x90000..0xB8000 and word 1 in 0x400000..0x418000 runs startFrontendSession, sets
 * progress 0x14, clears D_80146875 and sets D_80146874 to 0xC; flag 0x13 clear
 * with word 0 = 0xD8000 and word 1's high half in {3, 4} sets progress 0x25,
 * clears D_80146875, sets D_80146874 to 0xD and runs startFrontendSession; flag 0x14
 * clear with word 0 in 0x390000..0x3B8000 and word 1 in 0x480000..0x490000 runs
 * startFrontendSession, sets progress 0x31, clears D_80146875 and sets D_80146874 to
 * 0xE; flag 0x18 clear with word 1 in 0x340000..0x358000 and word 0 = 0x208000
 * stores 0xA in D_80146875, clears progress and sets D_80146874 to 0xF. Event
 * 0x1C, with flag 0x19 clear, word 0 in {0x230000, 0x238000} and word 1 in
 * 0x5F0000..0x600000 runs startFrontendSession, clears D_80146875 and sets D_80146874
 * to 0x11. The 0x20-byte frame keeps $ra, $s0, $s1 and $s2; the span is a
 * complete function with its own prologue and one jr $ra, holds no
 * byte-identical copy in the payload set, and was written directly from the
 * original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 dispatchScenarioEvent(s32 arg0, s32 arg1) {
  if (D_80143F00 == 3) {
    if (testSharedFlagBit(D_8014686C, 0x1F) != 0 &&
        testSharedFlagBit(D_8014686C, 0x20) == 0 &&
        (u32)(arg0 - 0x558000) <= 0x10000 &&
        (u32)(arg1 - 0x1C0000) <= 0x18000) {
      startFrontendSession();
      D_80146875 = 5;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146874 = 0x15;
      D_8014832E = 0;
      resolveFrontSelection(3, 0x330000, 0x140000, 0x81);
      return 1;
    }
  }
  if (D_80143F00 == 0xF) {
    if (testSharedFlagBit(D_8014686C, 0x19) == 0 &&
        arg1 > 0x510000 &&
        (u32)(arg0 - 0x360000) <= 0x18000) {
      startFrontendSession();
      D_80146875 = 0;
      D_80146874 = 5;
      return 1;
    }
  }
  if (D_80143F00 == 0x1A) {
    if (testSharedFlagBit(D_8014686C, 0x32) != 0) {
      if (testSharedFlagBit(D_8014686C, 7) == 0) {
        if (arg1 == 0x80000 && (u32)(arg0 - 0x340000) <= 0x18000) {
          D_80146866 = 0;
          D_80146875 = 0;
          D_80146874 = 8;
          resolveFrontSelection(0x1A, 0x70000, 0xD0000, 0x80);
        }
      } else if (testSharedFlagBit(D_8014686C, 0x34) != 0 &&
                 testSharedFlagBit(D_8014686C, 0x35) == 0 &&
                 arg1 == 0x80000 && (u32)(arg0 - 0x340000) <= 0x18000) {
        D_80146875 = 5;
        D_80146866 = 0;
        D_80146874 = 8;
        resolveFrontSelection(0x1A, 0x70000, 0xD0000, 0x81);
        D_80143F1F = 0x1F;
      }
    }
    if (frontSideRouteState == 1 &&
        testSharedFlagBit(D_8014686C, 0x34) != 0 &&
        testSharedFlagBit(D_8014686C, 0x35) == 0 &&
        arg0 > 0x4FFFF) {
      if (arg0 <= 0x90000 && arg1 > 0xF0000) {
        startFrontendSession();
        D_80146875 = 6;
        D_80146874 = 8;
        return 1;
      }
    }
    if (testSharedFlagBit(D_8014686C, 7) != 0 &&
        testSharedFlagBit(D_8014686C, 0x34) == 0 &&
        (arg1 == 0x320000 || arg1 == 0x328000) &&
        (u32)(arg0 - 0x1D0000) <= 0x30000) {
      startFrontendSession();
      g_ScenarioProgress = 0xA0;
      D_80146875 = 0;
      D_80146874 = 9;
      return 1;
    }
    if ((arg0 == 0x350000 || arg0 == 0x358000) &&
        (u32)(arg1 - 0x4C0000) <= 0x18000) {
      startFrontendSession();
      D_80146875 = 0;
      D_80146874 = 6;
      return 1;
    }
    if ((arg1 == 0x4C0000 || arg1 == 0x4C8000) &&
        (u32)(arg0 - 0x250000) <= 0x28000) {
      startFrontendSession();
      D_80146875 = 0xF;
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146874 = 0x19;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x2F) == 0 &&
        (u32)(arg0 - 0x300000) <= 0x20000 &&
        (arg1 == 0x2A0000 || arg1 == 0x298000)) {
      startFrontendSession();
      D_80146875 = 5;
      D_80146874 = 0x1A;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x30) == 0) {
      if ((u32)(arg0 - 0x310000) <= 0x10000 &&
          (arg1 == 0x250000 || arg1 == 0x248000)) {
        startFrontendSession();
        D_80146875 = 0xF;
        D_80146874 = 0x1A;
        return 1;
      }
      if ((arg0 == 0x3B0000 || arg0 == 0x3B8000) &&
          (u32)(arg1 - 0x260000) <= 0x38000) {
        startFrontendSession();
        D_80146875 = 0x14;
        D_80146874 = 0x1A;
        return 1;
      }
    }
    if (testSharedFlagBit(D_8014686C, 0x24) == 0) {
      if (testSharedFlagBit(D_8014686C, 0x25) == 0) {
        if ((arg0 == 0x298000 || arg0 == 0x2A8000) &&
            (u32)(arg1 - 0x500000) <= 0x40000) {
          u8 *sub = &scenarioWindowState;

          switch (*sub) {
          case 0:
            startFrontendSession();
            g_ScenarioProgress = 0;
            *sub = 0;
            D_80146866 = 0;
            D_80146867 = 0;
            D_80146875 = 0;
            D_80146874 = 0x18;
            return 1;
          case 1:
            startFrontendSession();
            g_ScenarioProgress = 1;
            *sub = 0;
            D_80146875 = 0x14;
            D_80146866 = 0;
            D_80146867 = 0;
            D_80146874 = 0x18;
            func_801BE1B0(0xD);
            return 1;
          }
        }
      } else {
        if ((arg0 == 0x298000 || arg0 == 0x2A8000) &&
            (u32)(arg1 - 0x500000) <= 0x40000) {
          u8 *sub = &scenarioWindowState;

          switch (*sub) {
          case 0:
            startFrontendSession();
            g_ScenarioProgress = 0;
            *sub = 0;
            D_80146875 = 0xA;
            D_80146866 = 0;
            D_80146867 = 0;
            D_80146874 = 0x18;
            func_801BE1B0(0xD);
            return 1;
          case 1:
            startFrontendSession();
            g_ScenarioProgress = 1;
            *sub = 0;
            D_80146875 = 0x14;
            D_80146866 = 0;
            D_80146867 = 0;
            D_80146874 = 0x18;
            func_801BE1B0(0xD);
            return 1;
          }
        }
      }
    }
  }
  if (D_80143F00 == 0x1B) {
    if ((arg0 == 0x278000 || arg0 == 0x288000) &&
        (u32)(arg1 - 0x250000) <= 0x28000) {
      startFrontendSession();
      D_80146875 = 0;
      D_80146874 = 0x1B;
      return 1;
    }
    if (D_80146254 == 2 &&
        testSharedFlagBit(D_8014686C, 0xF) == 0 &&
        (u32)(arg0 - 0x1B0000) <= 0x18000 &&
        arg1 == 0x1C8000) {
      D_80146875 = 0;
      D_80146874 = 0xA;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x10) == 0 &&
        (u32)(arg0 - 0x178000) <= 0x10000 &&
        (u32)(arg1 - 0x250000) <= 0x28000) {
      startFrontendSession();
      D_80146875 = 5;
      g_ScenarioProgress = 0;
      D_80146874 = 0xA;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x11) == 0 &&
        (u32)(arg0 - 0x90000) <= 0x28000 &&
        (u32)(arg1 - 0x400000) <= 0x18000) {
      startFrontendSession();
      g_ScenarioProgress = 0x14;
      D_80146875 = 0;
      D_80146874 = 0xC;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x13) == 0 &&
        arg0 == 0xD8000 &&
        (u32)((arg1 >> 16) - 3) < 2) {
      g_ScenarioProgress = 0x25;
      D_80146875 = 0;
      D_80146874 = 0xD;
      startFrontendSession();
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x14) == 0 &&
        (u32)(arg0 - 0x390000) <= 0x28000 &&
        (u32)(arg1 - 0x480000) <= 0x10000) {
      startFrontendSession();
      g_ScenarioProgress = 0x31;
      D_80146875 = 0;
      D_80146874 = 0xE;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 0x18) == 0 &&
        (u32)(arg1 - 0x340000) <= 0x18000 &&
        arg0 == 0x208000) {
      D_80146875 = 0xA;
      g_ScenarioProgress = 0;
      D_80146874 = 0xF;
      return 1;
    }
  }
  if (D_80143F00 == 0x1C) {
    if (testSharedFlagBit(D_8014686C, 0x19) == 0 &&
        (arg0 == 0x230000 || arg0 == 0x238000) &&
        (u32)(arg1 - 0x5F0000) <= 0x10000) {
      startFrontendSession();
      D_80146875 = 0;
      D_80146874 = 0x11;
      return 1;
    }
  }
  return 0;
}
