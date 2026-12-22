#include "bof3/bof3.h"

/* Shared event/route halfword the scenario state-1 handler dispatches on.
 * @source 0x80143F00 @kind data
 */
extern u16 D_80143F00;

/* Companion front-side byte of the same event tuple.
 * @source 0x80143F03 @kind data
 */
extern u8 frontSideRouteState;

/* Companion mode byte of the same event tuple.
 * @source 0x80143F06 @kind data
 */
extern u8 D_80143F06;

/* Shared 0x74-byte field-record table: the object byte findFreeRecord answers
 * selects the row whose lead, byte 5 and words 0x34, 0x38 and 0x3C this body
 * seeds, and whose lead byte the 0xBD arm raises bit 0x40 of.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];

/* Shared flag-bank word the arms probe through testSharedFlagBit and set through
 * setSharedFlagBit.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared scenario state byte the handler stores 2 in on every path.
 * @source 0x80146872 @kind data
 */
extern u8 D_80146872;

/* Shared primary state byte of the front-end state tuple, published by the
 * 0x8E, 0xBF and 0xC5 arms.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the same tuple, published by the 0x8E,
 * 0xBF and 0xC5 arms.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared tick halfword the 0x96 arm seeds with 0x3C.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared front-end step byte cleared by the 0x96 arm and published 0x1F by the
 * 0xAC arm.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared position halfwords passed to the move helper by the 0x8D, 0xAC and
 * 0xBF arms and written by the 0xAC arm.
 * @source 0x801492D8 @kind data
 */
extern s16 D_801492D8;
/* @source 0x801492DA @kind data
 */
extern s16 D_801492DA;
/* @source 0x801492DC @kind data
 */
extern s16 D_801492DC;

/* Shared coordinate words published by the 0xBF arm.
 * @source 0x80149308 @kind data
 */
extern s32 renderPairXState;
/* @source 0x8014930C @kind data
 */
extern s32 D_8014930C;

/* Shared scroll halfword the 0x8D, 0xAC and 0xBF arms seed.
 * @source 0x8014932C @kind data
 */
extern u16 D_8014932C;

/* Shared selector byte the 0x96 arm publishes 1 in.
 * @source 0x8014933B @kind data
 */
extern u8 overlayDrawMode;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 @kind function */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 @kind function */
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 @kind function */
void func_801BE1B0(u32 arg0);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void averagePaletteChannels(void);
u8 claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s32 arg3, u8 arg4, u32 arg5);
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 @kind function */
void func_801C1E3C(s32 arg0);
s32 sampleMapHeight(s32 x, s32 y);
u8 findFreeRecord(void); /* @source 0x8019601C @kind function */
void func_80153DE8(void);
void func_801F4584(void);
void dispatchSceneHandler(s32 arg0);

/* @source 0x801F7028
 * @behavior Scenario state 1 handler of this overlay, word 1 of the 13-word
 *           scenario state-handler run at 0x801FC418 that callStateHandler4
 *           indexes with the shared scenario state byte D_80146872, so no jal
 *           of the payload names it. It takes no arguments, returns nothing,
 *           and walks the shared event tuple (event halfword D_80143F00,
 *           companion front-side byte frontSideRouteState and mode byte D_80143F06)
 *           through the events 0xB, 0x2B, 0x67, 0x78, 0x8D, 0x8E, 0x90, 0x93,
 *           0x96, 0xAC, 0xBD, 0xBF, 0xC1 and 0xC5 before storing 2 into
 *           D_80146872.
 *
 * Event 0xB, when flag 0x13 of D_8014686C is set and flag 0x14 clear, clears
 * D_8014832E, runs dispatchSceneHandler(3), func_801BE1B0(5), stores -0x462 and
 * 0x3B8 in D_801492D8 and D_801492DC and runs averagePaletteChannels. Event
 * 0x2B under the same two flag probes runs dispatchSceneHandler(4),
 * func_801BE1B0(5) and func_801BFE34(0x150000, 0x190000, 0x22). Event 0x67
 * under the same probes runs dispatchSceneHandler(5), func_801BE1B0(1) and
 * func_801BFE34(0x4A0000, 0x220000, 0x1E); event 0x78 runs
 * dispatchSceneHandler(6) and func_801BE1B0(8) only. Event 0x8D, when flag 0x14
 * is clear, stores 0x7F00 in D_8014932C, runs dispatchSceneHandler(9),
 * func_801BE1B0(0), claimSignedVectorRecord(0x31, D_801492D8, D_801492DA,
 * D_801492DC, 0xF0, 0) and queueFrontendCue(0x200), and when frontSideRouteState reads 1
 * and flag 0x18 is clear it sets flag 0x18 through setSharedFlagBit, runs
 * func_801BE1B0(4) and func_801F4584. Event 0x8E, when flag 0x1B is clear, sets
 * flag 0x1B through setSharedFlagBit and runs dispatchSceneHandler(0xA); when
 * frontSideRouteState reads 2 and flag 0x1D is clear it sets flag 0x1D and runs
 * func_801BE1B0(1); when frontSideRouteState reads 3 and flag 0x1E is clear it sets flag
 * 0x1E, runs func_801BE1B0(2) and publishes 7 in D_80146874 and 6 in
 * D_80146875. Event 0x90, when flag 0x13 is set and flag 0x14 clear, runs
 * dispatchSceneHandler(7), func_801BE1B0(9) and func_801BFE34(0x288000,
 * 0x1D8000, 0x25). Event 0x93, when flag 0x35 is clear, sets flag 0x35.
 * Event 0x96, when flag 0xA is clear, runs dispatchSceneHandler(1) and
 * func_801BE1B0(0) at frontSideRouteState reading 0, then publishes 3 in frontSideRouteState and
 * 1 in overlayDrawMode; otherwise, when flag 0xB is clear and frontSideRouteState reads 0,
 * it runs dispatchSceneHandler(2), func_801BE1B0(2), clears D_8014832E and
 * seeds frontStepCountdownState with 0x3C. Event 0xAC, when frontSideRouteState reads 0, tests the
 * flags in order: with flag 0x12 clear it stores -0x2AA and 6 in D_801492D8
 * and D_801492DC, stores 0x900 in D_8014932C and runs
 * claimSignedVectorRecord(0x13, -0x2AA, D_801492DA, 0x3A2, 0xE7, 0); otherwise
 * with flag 0x13 set it continues through the clear probes of flags 0x14, 0x1F
 * and 0x30, where flag 0x14 clear publishes 0x1F in D_8014832E and runs
 * dispatchSceneHandler(8) and func_801BE1B0(8), flag 0x1F clear stores 0x200 in
 * D_8014932C, and flag 0x30 clear runs dispatchSceneHandler(0xC),
 * func_801BE1B0(0xB) and setSharedFlagBit(D_8014686C, 0x30), claims an object byte
 * through findFreeRecord and, unless that byte is 0xFF, seeds its 0x74-byte row
 * at recordTable (+0 = 1, +5 = 0x98, +0x34 = 0x1C8000, +0x38 = 0x268000 and
 * +0x3C = (sampleMapHeight(+0x34, +0x38) << 16) + 0x800000). Event 0xBD, when
 * flag 1 is set, raises bit 0x40 of the lead byte recordTable[0]. Event 0xBF,
 * when frontSideRouteState reads 0 and flag 5 is set, either handles a clear flag 6 by
 * storing 0x600 in D_8014932C, running claimSignedVectorRecord(0x31,
 * D_801492D8, D_801492DA, D_801492DC, 0xE8, 0), func_801C1E3C(0) and
 * func_801BE1B0(0), or with flag 6 set and flag 7 clear sets flag 7 and runs
 * func_801BE1B0(2); when frontSideRouteState reads 1 and flags 5 and 8 are both set it
 * sets flag 9, hands flags 5 to clearSharedFlagBit, runs func_801BE1B0(5), stores
 * 0x468000 and 0xD8000 in renderPairXState and D_8014930C, runs func_80153DE8 and
 * publishes 2 in D_80146874 and 0x1E in D_80146875. Event 0xC1, when flag 0 is
 * clear, sets flag 0, runs dispatchSceneHandler(0) and func_801BE1B0(0). Event
 * 0xC5, when flag 0xD is clear, sets flag 0xD, runs func_801BE1B0(1) and
 * publishes 5/0 in D_80146874/D_80146875; with D_80143F06 reading 5 and flag
 * 0xF clear it runs func_801BE1B0(2) and publishes 5/0xA. Every path ends by
 * storing 2 into D_80146872. Its 0x20-byte frame saves $ra at 0x1C, $s0 at
 * 0x18 for the record pointer of the 0xAC arm, and the two outgoing stack words
 * of the six-argument move-helper calls at 0x10 and 0x14.
 *
 * Name evidence: the body is word 1 of the reviewed 13-word scenario
 * state-handler run at 0x801FC418 (stateSeedState1 at word 0, this body at word
 * 1, callPrimaryStateHandler4 at word 2) that callStateHandler4 indexes with
 * the shared scenario state byte D_80146872, and it walks the shared event
 * tuple D_80143F00/frontSideRouteState/D_80143F06 before storing 2 into D_80146872, the
 * same role pattern as the exact sibling advanceScenarioRoutes (0x801F7DBC) and
 * advanceScenarioEvents (0x801FA6B4) of the other scenario overlays. It advances
 * the scenario state events, so it is named advanceScenarioStateEvents.
 *
 * Levers: the data lever is declined because the range opens with the
 * `addiu $sp, $sp, -0x20` prologue and the D_80143F00 event tests, ends with
 * `jr $ra` and holds a 0x20 frame and dozens of its own jal sites; the carve
 * lever is declined because the span is the complete declared row from
 * 0x801F7028 to the next declared entry 0x801F7960 with one prologue and one
 * return path; the clone lever is declined because a scan of all extracted
 * payloads under out/binaries finds no copy of this 0x938-byte span - the only
 * hit is this target's own payload at file offset 0x428.
 *
 * Shape: the statement order, flat independent event `if` blocks, flag-probe
 * guards, pointer-local record writes and declaration style follow the exact
 * scenario event-handler sibling advanceScenarioRoutes (0x801F7DBC), with
 * shared-cell and helper spellings from this target's exact sources
 * statePrimary2Steps, statePrimary4Steps, statePrimary6Steps and
 * requestWorldSideZone. Every literal, call constant and bound here is this
 * span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceScenarioStateEvents(void) {
  if (D_80143F00 == 0xB) {
    if (testSharedFlagBit(D_8014686C, 0x13) != 0 &&
        testSharedFlagBit(D_8014686C, 0x14) == 0) {
      D_8014832E = 0;
      dispatchSceneHandler(3);
      func_801BE1B0(5);
      D_801492D8 = -0x462;
      D_801492DC = 0x3B8;
      averagePaletteChannels();
    }
  }

  if (D_80143F00 == 0x2B) {
    if (testSharedFlagBit(D_8014686C, 0x13) != 0 &&
        testSharedFlagBit(D_8014686C, 0x14) == 0) {
      dispatchSceneHandler(4);
      func_801BE1B0(5);
      func_801BFE34(0x150000, 0x190000, 0x22);
    }
  }

  if (D_80143F00 == 0x67) {
    if (testSharedFlagBit(D_8014686C, 0x13) != 0 &&
        testSharedFlagBit(D_8014686C, 0x14) == 0) {
      dispatchSceneHandler(5);
      func_801BE1B0(1);
      func_801BFE34(0x4A0000, 0x220000, 0x1E);
    }
  }

  if (D_80143F00 == 0x78) {
    if (testSharedFlagBit(D_8014686C, 0x13) != 0 &&
        testSharedFlagBit(D_8014686C, 0x14) == 0) {
      dispatchSceneHandler(6);
      func_801BE1B0(8);
    }
  }

  if (D_80143F00 == 0x8D) {
    if (testSharedFlagBit(D_8014686C, 0x14) == 0) {
      D_8014932C = 0x7F00;
      dispatchSceneHandler(9);
      func_801BE1B0(0);
      claimSignedVectorRecord(0x31, D_801492D8, D_801492DA, D_801492DC, 0xF0, 0);
      queueFrontendCue(0x200);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x18) == 0) {
      setSharedFlagBit(D_8014686C, 0x18);
      func_801BE1B0(4);
      func_801F4584();
    }
  }

  if (D_80143F00 == 0x8E) {
    if (testSharedFlagBit(D_8014686C, 0x1B) == 0) {
      setSharedFlagBit(D_8014686C, 0x1B);
      dispatchSceneHandler(0xA);
    }
    if (frontSideRouteState == 2 && testSharedFlagBit(D_8014686C, 0x1D) == 0) {
      setSharedFlagBit(D_8014686C, 0x1D);
      func_801BE1B0(1);
    }
    if (frontSideRouteState == 3 && testSharedFlagBit(D_8014686C, 0x1E) == 0) {
      setSharedFlagBit(D_8014686C, 0x1E);
      func_801BE1B0(2);
      D_80146874 = 7;
      D_80146875 = 6;
    }
  }

  if (D_80143F00 == 0x90) {
    if (testSharedFlagBit(D_8014686C, 0x13) != 0 &&
        testSharedFlagBit(D_8014686C, 0x14) == 0) {
      dispatchSceneHandler(7);
      func_801BE1B0(9);
      func_801BFE34(0x288000, 0x1D8000, 0x25);
    }
  }

  if (D_80143F00 == 0x93) {
    if (testSharedFlagBit(D_8014686C, 0x35) == 0) {
      setSharedFlagBit(D_8014686C, 0x35);
    }
  }

  if (D_80143F00 == 0x96) {
    if (testSharedFlagBit(D_8014686C, 0xA) == 0) {
      if (frontSideRouteState == 0) {
        dispatchSceneHandler(1);
        func_801BE1B0(0);
      }
      frontSideRouteState = 3;
      overlayDrawMode = 1;
    } else if (testSharedFlagBit(D_8014686C, 0xB) == 0) {
      if (frontSideRouteState == 0) {
        dispatchSceneHandler(2);
        func_801BE1B0(2);
        D_8014832E = 0;
        frontStepCountdownState = 0x3C;
      }
    }
  }

  if (D_80143F00 == 0xAC) {
    if (frontSideRouteState == 0) {
      if (testSharedFlagBit(D_8014686C, 0x12) == 0) {
        D_801492D8 = -0x2AA;
        D_801492DC = 6;
        D_8014932C = 0x900;
        claimSignedVectorRecord(0x13, -0x2AA, D_801492DA, 0x3A2, 0xE7, 0);
      } else if (testSharedFlagBit(D_8014686C, 0x13) != 0) {
        if (testSharedFlagBit(D_8014686C, 0x14) == 0) {
          D_8014832E = 0x1F;
          dispatchSceneHandler(8);
          func_801BE1B0(8);
        } else if (testSharedFlagBit(D_8014686C, 0x1F) == 0) {
          D_8014932C = 0x200;
        } else if (testSharedFlagBit(D_8014686C, 0x30) == 0) {
          u8 index;
          u8* record;

          dispatchSceneHandler(0xC);
          func_801BE1B0(0xB);
          setSharedFlagBit(D_8014686C, 0x30);
          index = findFreeRecord();
          if (index != 0xFF) {
            record = &recordTable[(u32)index * 0x74u];
            *(s32*)(record + 0x34) = 0x1C8000;
            record[0] = 1;
            record[5] = 0x98;
            *(s32*)(record + 0x38) = 0x268000;
            *(s32*)(record + 0x3C) =
                (sampleMapHeight(*(s32*)(record + 0x34), 0x268000) << 16) +
                0x800000;
          }
        }
      }
    }
  }

  if (D_80143F00 == 0xBD) {
    if (testSharedFlagBit(D_8014686C, 1) != 0) {
      recordTable[0] |= 0x40;
    }
  }

  if (D_80143F00 == 0xBF) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 5) != 0) {
      if (testSharedFlagBit(D_8014686C, 6) == 0) {
        D_8014932C = 0x600;
        claimSignedVectorRecord(0x31, D_801492D8, D_801492DA, D_801492DC,
                                0xE8, 0);
        func_801C1E3C(0);
        func_801BE1B0(0);
      } else if (testSharedFlagBit(D_8014686C, 7) == 0) {
        setSharedFlagBit(D_8014686C, 7);
        func_801BE1B0(2);
      }
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 5) != 0 &&
        testSharedFlagBit(D_8014686C, 8) != 0) {
      setSharedFlagBit(D_8014686C, 9);
      clearSharedFlagBit(D_8014686C, 5);
      func_801BE1B0(5);
      renderPairXState = 0x468000;
      D_8014930C = 0xD8000;
      func_80153DE8();
      D_80146874 = 2;
      D_80146875 = 0x1E;
    }
  }

  if (D_80143F00 == 0xC1) {
    if (testSharedFlagBit(D_8014686C, 0) == 0) {
      setSharedFlagBit(D_8014686C, 0);
      dispatchSceneHandler(0);
      func_801BE1B0(0);
    }
  }

  if (D_80143F00 == 0xC5) {
    if (testSharedFlagBit(D_8014686C, 0xD) == 0) {
      setSharedFlagBit(D_8014686C, 0xD);
      func_801BE1B0(1);
      D_80146874 = 5;
      D_80146875 = 0;
    }
    if (D_80143F06 == 5 && testSharedFlagBit(D_8014686C, 0xF) == 0) {
      func_801BE1B0(2);
      D_80146874 = 5;
      D_80146875 = 0xA;
    }
  }

  D_80146872 = 2;
}
