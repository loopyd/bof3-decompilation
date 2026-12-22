#include "bof3/bof3.h"

/* Shared stage halfword the whole body gates on: every block compares it with
 * one stage constant and reloads it after the calls in the previous block.
 * @source 0x80143F00 @kind data
 */
extern u16 D_80143F00;

/* Shared sub-stage byte the 0x9E to 0xA6 and 0xAD blocks test before they
 * select a stage record.
 * @source 0x80143F03 @kind data
 */
extern u8 frontSideRouteState;

/* Shared flag-bank word every wait test hands to testSharedFlagBit and
 * setSharedFlagBit.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared flag-bank word the 0xBD block tests bit 1 of.
 * @source 0x80144EF8 @kind data
 */
extern u8 D_80144EF8;

/* Shared front-end mode byte the 0x2, 0xAC, 0xAD, 0xC6 and 0xAE blocks
 * publish 0 or 0x1F in.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared status halfword the 0x2D, 0x98 and 0x95 blocks seed.
 * @source 0x8014932C @kind data
 */
extern u16 D_8014932C;

/* Shared status bytes the same blocks publish mode 2 in. */
extern u8 D_80149333; /* @source 0x80149333 @kind data */
/* @source 0x8014933B @kind data
 */
extern u8 overlayDrawMode;

/* Shared position halfwords the move arm hands to claimSignedVectorRecord.
 * @source 0x801492D8 @kind data
 */
extern s16 D_801492D8;
/* @source 0x801492DA @kind data
 */
extern s16 D_801492DA;
/* @source 0x801492DC @kind data
 */
extern s16 D_801492DC;

/* Shared selection byte and its partner cells the 0x95 block arms, and the
 * front-end cell that block adds 0xC0000 to. */
extern u8 D_80147ACF; /* @source 0x80147ACF @kind data */
/* @source 0x80147A8C @kind data
 */
extern u32 D_80147A8C;
/* @source 0x80147AD6 @kind data
 */
extern u16 D_80147AD6;
/* Shared frame counter byte the 0xC6 block seeds with 4. */
extern u8 D_801FE754; /* @source 0x801FE754 @kind data */
/* Shared flag cell the 0x95 block clears. */
extern u8 D_801FE750; /* @source 0x801FE750 @kind data */
/* Shared front-end phase byte the body publishes 2 in at the end. */
extern u8 D_80146872; /* @source 0x80146872 @kind data */

/* Shared 0x74-byte field-record table: the object byte findFreeRecord answers
 * selects the row whose occupancy byte and byte 5 colour the 0xAD and 0xC6
 * blocks seed.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind data
 */
extern u8 frontEntryHandlerState[];

u8 findFreeRecord(void);
u8 func_801BE1B0(u32 arg0);
s32 testSharedFlagBit(u32 arg0, s32 arg1);
void setSharedFlagBit(u32 arg0, s32 arg1);
void selectStageRecordState(s32 arg0);
u8 claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u32 arg5);
void func_80161BBC(s32 arg0);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 @kind function */
void seedRaisedDistanceRecord(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4);

/* @source 0x801F9CFC
 * @behavior Stage-gate handler of this overlay: entry 1 of the three-word
 * handler table at 0x801FE66C that callProgressHandler4 selects with the
 * shared scenario-progress byte D_80146872. It walks the shared stage
 * halfword D_80143F00 through the overlay's scripted stages, gating the
 * stage arms on the shared flag bank D_8014686C, the frontSideRouteState sub-stage
 * byte and the D_80144EF8 bit bank, selecting stage records, seeding effect
 * rows and claiming the signed vector record, and ends by publishing 2 in
 * D_80146872.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStageGateChain(void) {
  u8 index;

  if (D_80143F00 == 2) {
    if (testSharedFlagBit(D_8014686C, 7) != 0 &&
        testSharedFlagBit(D_8014686C, 8) == 0) {
      D_8014832E = 0;
    }
  }
  if (D_80143F00 == 0x2D) {
    if (testSharedFlagBit(D_8014686C, 9) != 0 &&
        testSharedFlagBit(D_8014686C, 0xA) == 0) {
      D_8014932C = 0x5DC;
      D_80149333 = 2;
    }
  }
  if (D_80143F00 == 0x95) {
    if (testSharedFlagBit(D_8014686C, 0x16) != 0) {
      D_80147ACF = 2;
      overlayDrawMode = 2;
      D_8014932C = 0xD00;
      D_80147A8C += 0xC0000;
      D_80147AD6 = 0;
      D_801FE750 = 0;
      claimSignedVectorRecord(0x31, D_801492D8, D_801492DA, D_801492DC, 0xFF,
                              0);
    }
  }
  if (D_80143F00 == 0x98) {
    if (testSharedFlagBit(D_8014686C, 0xA) != 0 &&
        testSharedFlagBit(D_8014686C, 0xB) == 0) {
      D_8014932C = 0x5DC;
      D_80149333 = 2;
    }
  }
  if (D_80143F00 == 0x9E) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x20) == 0) {
      selectStageRecordState(0);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x21) == 0) {
      setSharedFlagBit(D_8014686C, 0x21);
    }
  }
  if (D_80143F00 == 0x9F) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x22) == 0) {
      selectStageRecordState(1);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x23) == 0) {
      setSharedFlagBit(D_8014686C, 0x23);
    }
  }
  if (D_80143F00 == 0xA0) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x24) == 0) {
      setSharedFlagBit(D_8014686C, 0x24);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x25) == 0) {
      selectStageRecordState(2);
    }
  }
  if (D_80143F00 == 0xA1) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x26) == 0) {
      setSharedFlagBit(D_8014686C, 0x26);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x27) == 0) {
      selectStageRecordState(3);
    }
  }
  if (D_80143F00 == 0xA2) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x28) == 0) {
      selectStageRecordState(4);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x29) == 0) {
      selectStageRecordState(5);
    }
  }
  if (D_80143F00 == 0xA3) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x2A) == 0) {
      selectStageRecordState(6);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x2B) == 0) {
      setSharedFlagBit(D_8014686C, 0x2B);
    }
  }
  if (D_80143F00 == 0xA4) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x2C) == 0) {
      selectStageRecordState(7);
    }
  }
  if (D_80143F00 == 0xA5) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x2D) == 0) {
      setSharedFlagBit(D_8014686C, 0x2D);
    }
    if (frontSideRouteState == 1 && testSharedFlagBit(D_8014686C, 0x2E) == 0) {
      selectStageRecordState(8);
    }
  }
  if (D_80143F00 == 0xA6) {
    if (frontSideRouteState == 0 && testSharedFlagBit(D_8014686C, 0x2F) == 0) {
      selectStageRecordState(9);
    }
  }
  if (D_80143F00 == 0xAC) {
    if (testSharedFlagBit(D_8014686C, 0x12) != 0) {
      D_8014832E = 0;
    }
  }
  if (D_80143F00 == 0xAD) {
    if (frontSideRouteState == 2) {
      if (testSharedFlagBit(D_8014686C, 0) == 0) {
        setSharedFlagBit(D_8014686C, 0);
        func_801BE1B0(3);
      }
      if (testSharedFlagBit(D_8014686C, 0x15) != 0 &&
          testSharedFlagBit(D_8014686C, 0x16) == 0) {
        index = findFreeRecord();
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74U] = 1;
          frontEntryHandlerState[(u32)index * 0x74U] = 0xAF;
        }
        seedRaisedDistanceRecord(0x2E8000, 0x6D0000, 2, 3, 3);
        dispatchSceneHandler(3);
        func_801BE1B0(0xA);
        D_8014832E = 0x1F;
      }
    }
  }
  if (D_80143F00 == 0xAE) {
    if (testSharedFlagBit(D_8014686C, 2) != 0 &&
        testSharedFlagBit(D_8014686C, 3) == 0) {
      seedRaisedDistanceRecord(0x440000, 0x20000, 0xC, 6, 1);
    }
    if (testSharedFlagBit(D_8014686C, 0xA) != 0 &&
        testSharedFlagBit(D_8014686C, 0xB) == 0) {
      func_80161BBC(0xA2);
      D_8014832E = 0;
    }
    if (testSharedFlagBit(D_8014686C, 0x13) != 0) {
      if (testSharedFlagBit(D_8014686C, 0x14) == 0) {
        D_8014832E = 0x1F;
        dispatchSceneHandler(2);
        func_801BE1B0(0x13);
      } else if (testSharedFlagBit(D_8014686C, 0x15) == 0) {
        D_8014832E = 0x1F;
      }
    }
  }
  if (D_80143F00 == 0xBD) {
    if (testSharedFlagBit((u32)&D_80144EF8, 1) != 0) {
      recordTable[0] |= 0x40;
    }
  }
  if (D_80143F00 == 0xC6) {
    if (testSharedFlagBit(D_8014686C, 0x13) != 0) {
      index = findFreeRecord();
      if (index != 0xFF) {
        recordTable[(u32)index * 0x74U] = 1;
        frontEntryHandlerState[(u32)index * 0x74U] = 0xAB;
      }
      index = findFreeRecord();
      if (index != 0xFF) {
        recordTable[(u32)index * 0x74U] = 1;
        frontEntryHandlerState[(u32)index * 0x74U] = 0xB0;
      }
      D_801FE754 = 4;
      D_8014832E = 0x1F;
    }
    if (testSharedFlagBit(D_8014686C, 0x14) != 0 &&
        testSharedFlagBit(D_8014686C, 0x15) == 0) {
      D_8014832E = 0x1F;
    }
    if (testSharedFlagBit(D_8014686C, 0x15) != 0 &&
        testSharedFlagBit(D_8014686C, 0x16) == 0) {
      D_801FE754 = 4;
      D_8014832E = 0x1F;
    }
  }
  D_80146872 = 2;
}
