#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u8 recordGameModeTable; /* @source 0x80145E98 */
extern u8 workRecordField79Table; /* @source 0x80145F09 */
extern u8 exeFlagBank[]; /* @source 0x80144F28 */
extern u8 D_80146874;
extern u8 D_80146875;
extern u32 D_8014686C;
extern u8 g_ScenarioProgress;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendSession(void);
void func_801BE1B0(u32 arg0);

/* @source 0x801FB464
 * @behavior Overlay event handler reached only from a table word: no in-image
 * jal names the address, its single image word is the word at 0x801FBF3C
 * (payload offset 0x533C), entry 2 of the null-terminated four-entry
 * code-pointer run at 0x801FBF34 whose base is published in emi/etc/game/00 at
 * 0x801C8488. It takes the two packed record words the frame was entered with,
 * saves them in $s0 and $s1 before any call and never writes either, and its
 * 0x20-byte frame keeps those two, $s2 and $ra. Every matched arm answers 1
 * after storing the shared primary state/sub-state pair D_80146874/D_80146875;
 * the body returns 0 when no arm matches.
 *
 * Route 0x56: when frontSideRouteState reads 1, flag bit 0x0E of D_8014686C is clear,
 * the first word equals 0x428000 and the second word's high half falls in
 * 0x3A..0x3B, it runs startFrontendSession and stores 4/0x14 in D_80146874/D_80146875.
 * Route 0x70: when frontSideRouteState reads 4, bit 0x0F is clear, the first word's high
 * half falls in 0x36..0x38, the second word's high half falls in 0x32..0x35,
 * and recordGameModeTable is non-zero and outside 6..7, it runs startFrontendSession and stores
 * 4/0 there. Route 0x7F: when frontSideRouteState reads 0, the first word equals 0x38000
 * and the second word's high half falls in 6..8, it sets bit 6 of D_8014686C
 * and continues to the later routes. Route 0x8F: with frontSideRouteState reading 0,
 * either bit 0x14 is clear and the first word equals 0x3B8000 with the second
 * word's high half in 0x1F..0x22, running startFrontendSession and storing 6/0x14, or
 * bits 0x1D set and 0x1E clear with the same packed window, running
 * startFrontendSession and storing 8/5; with frontSideRouteState reading 1, bit 0x11 clear and
 * the first word equal to 0x428000 with the second word's high half in
 * 0x64..0x66, it runs startFrontendSession and stores 6/0. Route 0x90: with the
 * front-side byte frontSideRouteState read once into $s2 and equal to 2, the first word
 * high half equal to 0x25 and the second word high half in 0x1D..0x1E, it
 * publishes the recordGameModeTable byte to scratchpad 0x1F800000, continues only while
 * that byte is zero or 6..7, and on bit 0x1B clear runs startFrontendSession and then
 * selects one of the func_801BE1B0 arms from the flag bits and the workRecordField79Table
 * byte: bit 0x18 clear calls func_801BE1B0(1) only when workRecordField79Table equals the
 * saved frontSideRouteState byte; bit 0x19 clear calls 4 for workRecordField79Table == 8, 3 for 5
 * and 2 otherwise; bit 0x1A clear calls 5 when workRecordField79Table != 7; else it calls 8
 * when workRecordField79Table == 7; every such arm stores 1 in g_ScenarioProgress and
 * answers 1. Route 0x91: when bit 0x2D of the shared exeFlagBank flag bank is
 * set, bit 0x0B of D_8014686C is clear, the first word's high half falls in
 * 0xA..0xB, the second word's high half falls in 0x62..0x64 and recordGameModeTable is
 * zero or 6..7, it clears g_ScenarioProgress, runs func_801BE1B0(9) and stores
 * 3/0x14. Route 0x97: when the first word equals 0x148000 and the second word's
 * high half falls in 0x12..0x1A, it runs startFrontendSession and stores 8/4.
 * Route 0x9B: with frontSideRouteState reading 0, bit 2 of D_8014686C clear, the first
 * word equal to 0x28000 and the second word's high half in 0x30..0x31, it runs
 * startFrontendSession and stores 2/0.
 *
 * Name evidence: the four-entry pointer run at 0x801FBF34 that carries the exact
 * sibling requestPackedRangesPacked (0x801FBA34) in its last slot also carries
 * this handler and callRecordCallback4 in entry 1; the two-argument packed
 * record ABI, the D_80146874/D_80146875 primary-state request pair and the
 * testSharedFlagBit/setSharedFlagBit flag helpers are the ones that exact sibling and
 * requestPrimaryPackedState (0x801FC8AC) document, while this body dispatches
 * the shared route halfword D_80143F00 through its eight request arms.
 *
 * Clone declined: a scan of this 0x5D0-byte body over all 398 extracted
 * payloads under out/binaries matched this span alone, at offset 0x4864 of
 * emi/scenario/scena13/00.bin, so no byte-identical or relocation-different
 * twin exists. Data classification declined: the span opens with a 0x20-byte
 * frame allocation, closes with `jr $ra` and holds sixteen calls, so it is a
 * function rather than a table or a bin fragment; carve declined for the same
 * reason.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestPackedRouteStates(s32 arg0, s32 arg1) {
  if (D_80143F00 == 0x56) {
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0xE) == 0 &&
        arg0 == 0x428000 && (u32)((arg1 >> 16) - 0x3A) < 2u) {
      startFrontendSession();
      D_80146874 = 4;
      D_80146875 = 0x14;
      return 1;
    }
  }
  if (D_80143F00 == 0x70) {
    if (frontSideRouteState == 4 && testSharedFlagBit(D_8014686C, 0xF) == 0 &&
        (u32)((arg0 >> 16) - 0x36) < 3u &&
        (u32)((arg1 >> 16) - 0x32) < 4u && recordGameModeTable != 0 &&
        (u32)(recordGameModeTable - 6) >= 2u) {
      startFrontendSession();
      D_80146874 = 4;
      D_80146875 = 0;
      return 1;
    }
  }
  if (D_80143F00 == 0x7F) {
    if (frontSideRouteState == 0 && arg0 == 0x38000 &&
        (u32)((arg1 >> 16) - 6) < 3u) {
      setSharedFlagBit(D_8014686C, 6);
    }
  }
  if (D_80143F00 == 0x8F) {
    if (frontSideRouteState == 0) {
      if (testSharedFlagBit(D_8014686C, 0x14) == 0 && arg0 == 0x3B8000 &&
          (u32)((arg1 >> 16) - 0x1F) < 4u) {
        startFrontendSession();
        D_80146874 = 6;
        D_80146875 = 0x14;
        return 1;
      }
      if (testSharedFlagBit(D_8014686C, 0x1D) != 0 &&
          testSharedFlagBit(D_8014686C, 0x1E) == 0 && arg0 == 0x3B8000 &&
          (u32)((arg1 >> 16) - 0x1F) < 4u) {
        startFrontendSession();
        D_80146874 = 8;
        D_80146875 = 5;
        return 1;
      }
    }
    if (frontSideRouteState == 1) {
      if (testSharedFlagBit(D_8014686C, 0x11) == 0 && arg0 == 0x428000 &&
          (u32)((arg1 >> 16) - 0x64) < 3u) {
        startFrontendSession();
        D_80146874 = 6;
        D_80146875 = 0;
        return 1;
      }
    }
  }
  if (D_80143F00 == 0x90) {
    u8 mode;
    u32 state;

    mode = frontSideRouteState;
    if (mode == 2 && (arg0 >> 16) == 0x25 &&
        (u32)((arg1 >> 16) - 0x1D) < 2u) {
      state = recordGameModeTable;
      PSX_REF(u8, SPAD_BASE) = state;
      if ((u32)(state - 6) < 2u || state == 0) {
        if (testSharedFlagBit(D_8014686C, 0x1B) == 0) {
          startFrontendSession();
          if (testSharedFlagBit(D_8014686C, 0x18) == 0) {
            if (workRecordField79Table == mode) {
              func_801BE1B0(1);
            }
          } else if (testSharedFlagBit(D_8014686C, 0x19) == 0) {
            if (workRecordField79Table == 8) {
              func_801BE1B0(4);
            } else if (workRecordField79Table == 5) {
              func_801BE1B0(3);
            } else {
              func_801BE1B0(2);
            }
          } else if (testSharedFlagBit(D_8014686C, 0x1A) == 0) {
            if (workRecordField79Table != 7) {
              func_801BE1B0(5);
            }
          } else {
            if (workRecordField79Table == 7) {
              func_801BE1B0(8);
            }
          }
          g_ScenarioProgress = 1;
          return 1;
        }
      }
    }
  }
  if (D_80143F00 == 0x91) {
    if (testSharedFlagBit((u32)exeFlagBank, 0x2D) != 0 &&
        testSharedFlagBit(D_8014686C, 0xB) == 0 &&
        (u32)((arg0 >> 16) - 0xA) < 2u &&
        (u32)((arg1 >> 16) - 0x62) < 3u &&
        (recordGameModeTable == 0 || (u32)(recordGameModeTable - 6) < 2u)) {
      g_ScenarioProgress = 0;
      func_801BE1B0(9);
      D_80146874 = 3;
      D_80146875 = 0x14;
      return 1;
    }
  }
  if (D_80143F00 == 0x97) {
    if (arg0 == 0x148000 && (u32)((arg1 >> 16) - 0x12) < 9u) {
      startFrontendSession();
      D_80146874 = 8;
      D_80146875 = 4;
      return 1;
    }
  }
  if (D_80143F00 == 0x9B) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 2) == 0 &&
        arg0 == 0x28000 && (u32)((arg1 >> 16) - 0x30) < 2u) {
      startFrontendSession();
      D_80146874 = 2;
      D_80146875 = 0;
      return 1;
    }
  }
  return 0;
}
