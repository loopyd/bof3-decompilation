#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 frontSideRouteState;
extern u16 D_80143F04;
extern u8 D_80143BB0;
extern u16 frontModeGateState;
extern u16 D_80146258;
extern u8 D_80146872;
extern u8 D_80146874;
extern u8 D_80146875;
extern u32 D_8014686C;
extern u8 D_8014832E;
extern s16 D_801492D8;
extern s16 D_801492DA;
extern s16 D_801492DC;
extern s16 D_8014932C;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[];
extern u8 frontEntryValueTable[];
extern u8 frontEntryStepTable[]; /* @source 0x80143FD4 */
extern u8 entryOriginXTable[];
extern u8 entryOriginYTable[];
extern u8 entryOriginZTable[];
extern u8 D_801FBFEC;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendSession(void);
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void queueFrontendCue(u32 arg0); /* @source 0x8015DF18 */
u8 findFreeRecord(void);
void func_801BE1B0(u32 arg0);
void func_801F3E60(u32 arg0);
void dispatchSceneHandler(u8 index);
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                 u32 context_b, u8 context_kind);
void claimActivateBothActivation(void);
void claimActivateBothActivation2(void);

/* @source 0x801F7DBC
 * @behavior Scenario state 1 handler of this overlay, word 1 of the
 * twelve-word scenario state-handler run at 0x801FBF48 that callStateHandler3
 * indexes with the shared scenario state byte D_80146872, so no jal of the
 * payload names it. It takes no arguments, returns nothing, and walks the
 * shared event tuple (route halfword D_80143F00, companion byte frontSideRouteState and
 * route word D_80143F04) through the routes 0x56, 0x58, 0x7E, 0x8F, 0x90, 0x91
 * and 0xC2 before storing 2 into D_80146872.
 *
 * Route 0x56: when frontSideRouteState reads 1, D_80143F04 reads 0x70, flag bit 0x0C of
 * D_8014686C is set and bit 0x0D clear, it runs startFrontendSession and stores 4 in
 * D_80146874 with 0xA in D_80146875; when frontSideRouteState reads 0, bit 0x0D is set
 * and bit 0x0E clear, it runs dispatchSceneHandler(4) and func_801BE1B0(0).
 * Route 0x58: when D_80143F04 reads 0x91 and flag bit 0x0B is clear, it stores
 * -0x2D6 in D_801492D8, 0x2F2 in D_801492DC and 0x5DC in D_8014932C.
 * Route 0x70: when frontSideRouteState reads 4 and bit 0x0C is clear, it runs
 * func_801BE1B0(2) and sets bit 0x0C.
 * Route 0x7E: when flag bit 0 is clear, it runs func_801BE1B0(0), stores -0x386
 * in D_801492D8, 0x150 in D_801492DC and arms D_80146874 to 1 with D_80146875
 * cleared.
 * Route 0x8F: with frontSideRouteState reading 0, either flag bit 0x11 is clear and it
 * stores -0x2C0/0x10E in D_801492D8/D_801492DC, claims a front-end record
 * through findFreeRecord, publishes the returned index in D_801FBFEC and, unless
 * the index is 0xFF, seeds that 0x74-byte row (+0 = 1, +5 = 0x13, +0x64 = -0x2AA,
 * +0x6C = 0x2C6, +9 = 0xFF and +0x68 = the signed channel word D_801492DA); or
 * with bit 0x11 set, bit 0x12 clear it runs func_801F3E60(1), clears D_8014832E
 * and runs queueFrontendCue(0x203), while with bit 0x12 set and bit 0x13 clear it
 * runs dispatchSceneHandler(6), func_801BE1B0(6) and sets bit 0x13. With
 * frontSideRouteState reading 2 it runs dispatchSceneHandler(5) and func_801BE1B0(3)
 * while bit 0x11 is clear, or func_801F3E60(0) while bit 0x12 is clear. With
 * frontSideRouteState reading 1, when bit 0x11 is clear and the packed window matches, it
 * runs startFrontendSession and stores 6/0 in D_80146874/D_80146875.
 * Route 0x90: it sets bit 0x1F, then with frontSideRouteState reading 2 and bit 0x17
 * clear it queues func_8015D4F8(0, 0, 0x64, 0x10), runs func_801BE1B0(0) and
 * stores 7/0 in D_80146874/D_80146875.
 * Route 0x91: with frontSideRouteState reading 0 and bit 7 clear it runs
 * func_801BE1B0(5) and stores 3/0 in D_80146874/D_80146875; with frontSideRouteState
 * reading 4 and bit 8 clear it runs func_801BE1B0(6) and sets bit 8.
 * Route 0xC2: when bit 2 is clear it runs dispatchSceneHandler(1),
 * func_801BE1B0(0), claimActivateBothActivation(), stores -0xE00 in D_8014932C,
 * claims a front-end record through findFreeRecord and, unless that index is
 * 0xFF, seeds the 0x74-byte row (+0 = 1, +5 = 0x31, +0x64 = -0x2AA,
 * +0x6C = 0x200, +0xC = 0, +9 = 0x1E and +0x68 = D_801492DA); when bit 2 is set,
 * bit 3 is set and bit 4 clear it runs dispatchSceneHandler(2),
 * func_801BE1B0(2) and claimActivateBothActivation2(). Every path ends by
 * storing 2 into D_80146872. Its 0x18-byte frame keeps only $ra at 0x10.
 *
 * Name evidence: 0x80143F00 is the shared route/event halfword the exact
 * siblings advanceScenarioEvents (0x801FA6B4) and stateRouteStageHandler
 * (0x801F92DC) dispatch on, both of which also finish by storing 2 into
 * D_80146872; frontSideRouteState is the companion front-side byte and D_80143F04 the
 * route word. The record fields and the findFreeRecord claim role follow the
 * exact sibling claimSelectorContextBank (0x801F84B8, this target).
 *
 * Clone declined: a scan of this 0x6B8-byte body over all 398 extracted
 * payloads under out/binaries matched this span alone, at offset 0x11BC of
 * emi/scenario/scena13/00.bin, so no byte-identical or relocation-different
 * twin exists. Data classification declined: the span opens with a frame
 * allocation, closes with `jr $ra` and holds twenty calls, so it is a function
 * rather than a table or a bin fragment; carve declined for the same reason.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceScenarioRoutes(void) {
  if (D_80143F00 == 0x56) {
    if (frontSideRouteState == 1 && D_80143F04 == 0x70 &&
        testSharedFlagBit(D_8014686C, 0xC) != 0 &&
        testSharedFlagBit(D_8014686C, 0xD) == 0) {
      startFrontendSession();
      D_80146874 = 4;
      D_80146875 = 0xA;
    }
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0xD) != 0 &&
        testSharedFlagBit(D_8014686C, 0xE) == 0) {
      dispatchSceneHandler(4);
      func_801BE1B0(0);
    }
  }
  if (D_80143F00 == 0x58) {
    if (D_80143F04 == 0x91 && testSharedFlagBit(D_8014686C, 0xB) == 0) {
      D_801492D8 = -0x2D6;
      D_801492DC = 0x2F2;
      D_8014932C = 0x5DC;
    }
  }
  if (D_80143F00 == 0x70) {
    if (frontSideRouteState == 4 && testSharedFlagBit(D_8014686C, 0xC) == 0) {
      func_801BE1B0(2);
      setSharedFlagBit(D_8014686C, 0xC);
    }
  }
  if (D_80143F00 == 0x7E) {
    if (testSharedFlagBit(D_8014686C, 0) == 0) {
      func_801BE1B0(0);
      D_801492D8 = -0x386;
      D_801492DC = 0x150;
      D_80146874 = 1;
      D_80146875 = 0;
    }
  }
  if (D_80143F00 == 0x8F) {
    if (frontSideRouteState == 0) {
      if (testSharedFlagBit(D_8014686C, 0x11) == 0) {
        u8 index;
        u8 slot;

        D_801492D8 = -0x2C0;
        D_801492DC = 0x10E;
        index = findFreeRecord();
        D_801FBFEC = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 116] = 1;
          frontEntryHandlerState[(u32)D_801FBFEC * 116] = 0x13;
          slot = D_801FBFEC;
          *(s32 *)(entryOriginXTable + (u32)slot * 116) = -0x2AA;
          *(s32 *)(entryOriginYTable + (u32)slot * 116) = (s32)D_801492DA;
          *(s32 *)(entryOriginZTable + (u32)slot * 116) = 0x2C6;
          frontEntryValueTable[(u32)slot * 116] = 0xFF;
        }
      } else if (testSharedFlagBit(D_8014686C, 0x12) == 0) {
        func_801F3E60(1);
        D_8014832E = 0;
        queueFrontendCue(0x203);
      } else if (testSharedFlagBit(D_8014686C, 0x13) == 0) {
        dispatchSceneHandler(6);
        func_801BE1B0(6);
        setSharedFlagBit(D_8014686C, 0x13);
      }
    }
    if (frontSideRouteState == 2) {
      if (testSharedFlagBit(D_8014686C, 0x11) == 0) {
        dispatchSceneHandler(5);
        func_801BE1B0(3);
      } else if (testSharedFlagBit(D_8014686C, 0x12) == 0) {
        func_801F3E60(0);
      }
    }
  }
  if (D_80143F00 == 0x90) {
    setSharedFlagBit(D_8014686C, 0x1F);
    if (frontSideRouteState == 2 && testSharedFlagBit(D_8014686C, 0x17) == 0) {
      func_8015D4F8(0, 0, 0x64, 0x10);
      func_801BE1B0(0);
      D_80146874 = 7;
      D_80146875 = 0;
    }
  }
  if (D_80143F00 == 0x91) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 7) == 0) {
      func_801BE1B0(5);
      D_80146874 = 3;
      D_80146875 = 0;
    }
    if (frontSideRouteState == 4 && testSharedFlagBit(D_8014686C, 8) == 0) {
      func_801BE1B0(6);
      setSharedFlagBit(D_8014686C, 8);
    }
  }
  if (D_80143F00 == 0xC2) {
    if (testSharedFlagBit(D_8014686C, 2) == 0) {
      u8 index;
      u8 slot;

      dispatchSceneHandler(1);
      func_801BE1B0(0);
      claimActivateBothActivation();
      D_8014932C = -0xE00;
      index = findFreeRecord();
      D_801FBFEC = index;
      if (index != 0xFF) {
        recordTable[(u32)index * 116] = 1;
        frontEntryHandlerState[(u32)D_801FBFEC * 116] = 0x31;
        slot = D_801FBFEC;
        *(s32 *)(entryOriginXTable + (u32)slot * 116) = -0x2AA;
        *(s32 *)(entryOriginYTable + (u32)slot * 116) = (s32)D_801492DA;
        *(s32 *)(entryOriginZTable + (u32)slot * 116) = 0x200;
        *(s32 *)(frontEntryStepTable + (u32)slot * 116) = 0;
        frontEntryValueTable[(u32)slot * 116] = 0x1E;
      }
    } else if (testSharedFlagBit(D_8014686C, 3) != 0 &&
               testSharedFlagBit(D_8014686C, 4) == 0) {
      dispatchSceneHandler(2);
      func_801BE1B0(2);
      claimActivateBothActivation2();
    }
  }
  D_80146872 = 2;
}
