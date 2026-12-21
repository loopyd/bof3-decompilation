#include "bof3/bof3.h"

/* @source 0x80143F00 @kind data */
extern u16 D_80143F00;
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
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801FCD68
 * @behavior Overlay coordinate-zone handler called with two position words:
 * it reads the shared route word D_80143F00 and tests it against eight world
 * zones, each arm gating on the shared flag word D_8014686C through the
 * bit-test helper testSharedFlagBit and on the two position words. Zone 0x31 runs
 * while bit 9 is set, bit 0x0B is clear, x reads 0x4D0000 or 0x4D8000 and
 * (u32)(y - 0x210000) <= 0x48000, and it requests primary state 7. Zone 0x34
 * first tests bit 5: while that bit is clear it requires
 * (u32)(x - 0x930000) <= 0x18000 and y reading 0x60000 or 0x68000 and requests
 * primary state 4; while bit 5 is set it requires bit 9 clear,
 * (u32)(x - 0x840000) <= 0x28000 and y in 0xC0000, 0xC8000, 0x180000 or
 * 0x188000, and then runs startFrontendSession, advances the shared sub-state byte
 * D_80146875 to 0x14, clears g_ScenarioProgress, scenarioWindowState, D_80146866 and
 * D_80146867 and requests primary state 4. Zone 0x43 requires y reading
 * 0x340000 or 0x348000 and (u32)(x - 0x1D0000) <= 0x18000 and requests primary
 * state 0xB. Zone 0x44 requires bit 0 clear, y reading 0x240000 or 0x248000 and
 * (u32)(x - 0x190000) <= 0x68000 and requests primary state 1. Zone 0x4E
 * requires bit 0x3D set and then tests bit 0x32: while that bit is clear, x in
 * 0x288000 or 0x290000 with (u32)(y - 0x7E0000) <= 0x38000 requests primary
 * state 0x13, and otherwise x in 0x1F0000 or 0x1F8000 with
 * (u32)(y - 0x710000) <= 0x18000 requests primary state 0x14; while bit 0x32
 * is set, the same 0x1F0000/0x1F8000 window requests primary state 0x16. Every
 * requesting arm runs its own guard chain and then calls the shared front-end
 * startup helper startFrontendSession, clears g_ScenarioProgress, scenarioWindowState,
 * D_80146866, D_80146867 and D_80146875, stores its constant into D_80146874
 * and answers 1; any unmatched zone or coordinate answers 0 without touching
 * state. It reads no state other than the route word, the flag word and the
 * two arguments, and the 0x20-byte frame keeps $ra plus the two argument words
 * in $s1/$s0 across the calls. Its 936 bytes were written from the
 * zone-handler statement order, unsigned window spelling, mode-constant compare
 * chains and shared success tail of the exact sibling requestPrimaryWorldZone
 * (0x801FC91C), with this span's own zone values, flag ids, coordinate windows,
 * primary-state answers and the extra sub-state publication of the bit-5-set
 * arm read from its bytes. The compare against two constants that share a high
 * halfword is written as `a == 0x...0000 || a == 0x...8000` so the compiler
 * reuses the `lui` halfword across both tests, as the original does. The name
 * records the evidenced coordinate-zone lookup that produces a primary-state
 * request.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stateZoneLookupRequest(s32 x, s32 y) {
  if (D_80143F00 == 0x31 &&
      testSharedFlagBit(D_8014686C, 9) != 0 &&
      testSharedFlagBit(D_8014686C, 0xB) == 0 &&
      (x == 0x4D0000 || x == 0x4D8000) &&
      (u32)(y - 0x210000) <= 0x48000) {
    startFrontendSession();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 7;
    return 1;
  }
  if (D_80143F00 == 0x34) {
    if (testSharedFlagBit(D_8014686C, 5) == 0) {
      if ((u32)(x - 0x930000) <= 0x18000 &&
          (y == 0x60000 || y == 0x68000)) {
        startFrontendSession();
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146875 = 0;
        D_80146874 = 4;
        return 1;
      }
    } else {
      if (testSharedFlagBit(D_8014686C, 9) == 0 &&
          (u32)(x - 0x840000) <= 0x28000 &&
          (y == 0xC0000 || y == 0xC8000 || y == 0x180000 ||
              y == 0x188000)) {
        startFrontendSession();
        D_80146875 = 0x14;
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146874 = 4;
        return 1;
      }
    }
  }
  if (D_80143F00 == 0x43 &&
      (y == 0x340000 || y == 0x348000) &&
      (u32)(x - 0x1D0000) <= 0x18000) {
    startFrontendSession();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0xB;
    return 1;
  }
  if (D_80143F00 == 0x44 &&
      testSharedFlagBit(D_8014686C, 0) == 0 &&
      (y == 0x240000 || y == 0x248000) &&
      (u32)(x - 0x190000) <= 0x68000) {
    startFrontendSession();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 1;
    return 1;
  }
  if (D_80143F00 == 0x4E &&
      testSharedFlagBit(D_8014686C, 0x3D) != 0) {
    if (testSharedFlagBit(D_8014686C, 0x32) == 0) {
      if (x == 0x288000 || x == 0x290000) {
        if ((u32)(y - 0x7E0000) <= 0x38000) {
          startFrontendSession();
          g_ScenarioProgress = 0;
          scenarioWindowState = 0;
          D_80146866 = 0;
          D_80146867 = 0;
          D_80146875 = 0;
          D_80146874 = 0x13;
          return 1;
        }
      } else if ((x == 0x1F0000 || x == 0x1F8000) &&
          (u32)(y - 0x710000) <= 0x18000) {
        startFrontendSession();
        g_ScenarioProgress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146875 = 0;
        D_80146874 = 0x14;
        return 1;
      }
      return 0;
    }
    if ((x == 0x1F0000 || x == 0x1F8000) &&
        (u32)(y - 0x710000) <= 0x18000) {
      startFrontendSession();
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0x16;
      return 1;
    }
  }
  return 0;
}
