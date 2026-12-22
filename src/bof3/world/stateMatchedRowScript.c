#include "bof3/bof3.h"

/* Shared state-entry tuple of the front-end state machine: the primary state
 * byte 0x801448EB and the sub-state byte 0x801448EC that this overlay's
 * entry gate requestMatchedRowSubstate publishes with the matched row code,
 * and the countdown halfword 0x801448EE the arms of this script step.
 * @source 0x801448EC @kind data
 */
extern u8 fairyProgress; /* @source 0x801448EC */
/* @source 0x801448EB @kind data */
extern u8 uiMode; /* @source 0x801448EB */
/* @source 0x801448EE @kind data */
extern u16 frontendCountdownState; /* @source 0x801448EE */

/* Shared scenario byte 0x80146867 the pairing arms carry and the arms of this
 * body compare against 0x40 and clear; the same byte the scenario overlays
 * publish their claimed work-record index through.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared 0x74-byte work-record table of the main executable: base 0x80143FC8
 * held by recordTable, the dispatch byte at row offset 0x05 the arms set
 * through frontEntryHandlerState, the category byte at row offset 0x09 set through
 * frontEntryValueTable, and the three word columns at row offsets 0x64, 0x68 and 0x6C
 * reached through their own bases. The arms re-form each column base with one
 * lui plus the row offset, which is why each column keeps its own symbol.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[]; /* @source 0x80143FC8 */
/* @source 0x80143FCD @kind table */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD */
/* @source 0x80143FD1 @kind table */
extern u8 frontEntryValueTable[]; /* @source 0x80143FD1 */
/* @source 0x8014402C @kind table */
extern u8 entryOriginXTable[]; /* @source 0x8014402C */
/* @source 0x80144030 @kind table */
extern u8 entryOriginYTable[]; /* @source 0x80144030 */
/* @source 0x80144034 @kind table */
extern u8 entryOriginZTable[]; /* @source 0x80144034 */

/* Shared signed halfword the paired arms copy into the 0x80144030 row word.
 * @source 0x801492DA @kind data
 */
extern s16 D_801492DA;

/* Three consecutive shared bytes at the head of the work-record run at
 * 0x80145E90 that the effect arms seed.
 * @source 0x80145E91 @kind data
 */
extern u8 workRecordGateTable; /* @source 0x80145E91 */
/* @source 0x80145E92 @kind data */
extern u8 workRecordTypeTable; /* @source 0x80145E92 */
/* @source 0x80145E93 @kind data */
extern u8 frontendRequestSelectorState; /* @source 0x80145E93 */

/* Shared gate byte tested by the effect arms before they run.
 * @source 0x80149332 @kind data
 */
extern u8 viewGateState;

/* Shared word pair the arms copy from 0x80145EC4/0x80145EC8 and overwrite
 * with fixed 16.16 points.
 * @source 0x80149308 @kind data
 */
extern u32 renderPairXState; /* @source 0x80149308 */
/* @source 0x8014930C @kind data */
extern u32 D_8014930C;
/* @source 0x80145EC4 @kind data */
extern u32 sharedPositionXState; /* @source 0x80145EC4 */
/* @source 0x80145EC8 @kind data */
extern u32 sharedPositionYState; /* @source 0x80145EC8 */

/* Shared gate halfword tested by two effect arms.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState; /* @source 0x80143C40 */

/* Shared main-RAM flag bank of the main executable, used only as the base
 * argument of the shared flag helpers below.
 * @source 0x80144F28 @kind data
 */
extern u8 exeFlagBank; /* @source 0x80144F28 */

/* Scratchpad byte the two row-claim arms publish the claimed slot into. The
 * original materialises the absolute address with one lui plus addiu of the
 * symbol's low half, so the cell keeps its own symbol here.
 * @source 0x1F800000 @kind data
 */
extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 */

/* Shared front-end and flag services of the main executable: the release
 * helper 0x8015C058, the flag setter 0x8015B580, the flag clearer 0x8015B5A8,
 * the flag tester 0x8015B5D4, the sound cue helper 0x8015DF18, the action
 * trigger 0x801C601C, the work-record claim 0x8019601C and the front
 * selector request 0x8019FA28 that this target's exact lifts bind by name.
 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC @kind function */
void func_801C601C(u32 arg0);
u8 findFreeRecord(void); /* @source 0x8019601C */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* In-payload step of the chained front-end effect driven by the shared step
 * halfword 0x801448EE. */
u8 stepSpanDelegateWalk(u32 arg0);

/* @source 0x801F45EC
 * @behavior Front-end state script of the primary state 0x14 family: it
 *   switches on the signed byte (fairyProgress - 2), so states 2 through 0x24
 *   index the 35-word jump table held in this payload's leading table data at
 *   0x801F2C04 and every other value returns untouched. States 2, 4 and 6
 *   carry the shared scenario byte D_80146867 and store 8 into the sub-state.
 *   State 8 releases the front-end through releaseFrontendOverlay and clears the state
 *   tuple when D_80146867 reads zero. State 10 clears flag 0x2C of the bank
 *   0x80144F28, requests cue 0x200, triggers action 0 with func_801C601C and
 *   claims a row with findFreeRecord: the claimed slot is published into the
 *   scratchpad byte 0x1F800000 and, unless it reads 0xFF, the row it indexes
 *   at the 0x74 stride takes 1 in recordTable, 0x13 in frontEntryHandlerState, -0x31A in
 *   entryOriginXTable, D_801492DA in entryOriginYTable, 0x260 in entryOriginZTable and 0x30 in
 *   frontEntryValueTable, and the sub-state advances to 0x0B. State 11 waits for
 *   D_80146867 to read 0x40 before it stores 0x0C, clears the countdown and
 *   requests cue 0x204. State 12 increments the countdown, runs
 *   stepSpanDelegateWalk and separates its answers: 1 returns, 0 tests flag
 *   0x2D of the bank and, while that flag is clear, requests cues 0x205 and
 *   0x207 and stores 0x1E, otherwise requests cue 0x205 and stores 0x14, and
 *   any other answer takes that same 0x205 and 0x14 tail. State 20 claims a
 *   row the same way as state 10 with the word values -0x2AA and 0x200, copies
 *   0x80145EC4/0x80145EC8 into 0x80149308/0x8014930C and stores 0x15. State
 *   21 clears D_80146867 and stores 0x16 while viewGateState reads zero. State
 *   22 clears flag 0x2C, releases the front-end and clears the state tuple.
 *   State 25 seeds 2/3/0 into workRecordGateTable..frontendRequestSelectorState, 0x17 into the countdown
 *   and 0x1A into the sub-state. State 26 decrements the countdown while it is
 *   nonzero; at zero it releases the front-end, requests the selector context
 *   (seed 0x91, words 0x3B8000 and 0x5D0000, kind 0x82), tests flag 0x2E and,
 *   while clear, requests cue 0x20C and sets that flag, then clears the state
 *   tuple. State 30 requests front-end mode 8 through setFrontLocalMode, stores
 *   0x308000 and 0x638000 into 0x80149308/0x8014930C and advances to 0x1F.
 *   State 31, while the gate halfword frontModeGateState reads zero, requests mode 9,
 *   claims a row the same way as state 10 with the single 0x3E value in
 *   frontEntryHandlerState, and advances to 0x20. State 32 reloads the countdown to 0x1E
 *   and stores 0x21 while viewGateState reads zero. State 33 decrements the
 *   countdown at zero by stepping it only while nonzero and stores 0x22.
 *   State 34 sets flag 0x2D and requests the selector context (seed 0x91,
 *   words 0xA0000 and 0x630000, kind 0x80) before storing 0x23. State 35
 *   reloads the countdown to 0x5A and stores 0x24 while frontModeGateState reads
 *   zero. State 36 decrements the countdown while nonzero; at zero it requests
 *   the selector context (seed 0x91, words 0x3E0000 and 0x5F0000, kind 1) and
 *   stores 0x16. Takes no arguments, returns nothing and keeps the 0x18-byte
 *   frame only for $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateMatchedRowScript(
    void) {
  switch ((s8)(fairyProgress - 2)) {
  case 0:
  case 2:
  case 4:
    {
      u8* state = &fairyProgress;

      D_80146867 = *state;
      *state = 8;
    }
    break;
  case 6:
    if (D_80146867 == 0) {
      releaseFrontendOverlay();
      uiMode = 0;
      fairyProgress = 0;
    }
    break;
  case 8:
    setSharedFlagBit((u32)&exeFlagBank, 0x2C);
    queueFrontendCue(0x200);
    func_801C601C(0);
    {
      u8* slot;
      u8 result;

      result = findFreeRecord();
      slot = &scratchpadTypeFlagsTable;
      *slot = result;
      if (result != 0xFF) {
        recordTable[*slot * 0x74] = 1;
        frontEntryHandlerState[*slot * 0x74] = 0x13;
        *(s32*)(entryOriginXTable + *slot * 0x74) = -0x31A;
        *(s32*)(entryOriginYTable + *slot * 0x74) = D_801492DA;
        *(s32*)(entryOriginZTable + *slot * 0x74) = 0x260;
        frontEntryValueTable[*slot * 0x74] = 0x30;
        fairyProgress = 0xB;
      }
    }
    break;
  case 9:
    if (D_80146867 == 0x40) {
      fairyProgress = 0xC;
      frontendCountdownState = 0;
      queueFrontendCue(0x204);
    }
    break;
  case 10:
    {
      u16* countdown = &frontendCountdownState;
      u8 result;

      *countdown = *countdown + 1;
      result = stepSpanDelegateWalk(*countdown);
      if (result != 0) {
        if (result != 1) {
          queueFrontendCue(0x205);
          fairyProgress = 0x14;
        }
        break;
      }
      if (testSharedFlagBit((u32)(countdown + 0x31D), 0x2D) == 0) {
        queueFrontendCue(0x205);
        queueFrontendCue(0x207);
        fairyProgress = 0x1E;
      } else {
        queueFrontendCue(0x205);
        fairyProgress = 0x14;
      }
    }
    break;
  case 18:
    {
      u8* slot;
      u8 result;

      result = findFreeRecord();
      slot = &scratchpadTypeFlagsTable;
      *slot = result;
      if (result != 0xFF) {
        recordTable[*slot * 0x74] = 1;
        frontEntryHandlerState[*slot * 0x74] = 0x13;
        *(s32*)(entryOriginXTable + *slot * 0x74) = -0x2AA;
        *(s32*)(entryOriginYTable + *slot * 0x74) = D_801492DA;
        *(s32*)(entryOriginZTable + *slot * 0x74) = 0x200;
        frontEntryValueTable[*slot * 0x74] = 0x30;
        renderPairXState = sharedPositionXState;
        D_8014930C = sharedPositionYState;
        fairyProgress = 0x15;
      }
    }
    break;
  case 19:
    if (viewGateState == 0) {
      D_80146867 = 0;
      fairyProgress = 0x16;
    }
    break;
  case 20:
    clearSharedFlagBit((u32)&exeFlagBank, 0x2C);
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 23:
    workRecordGateTable = 2;
    workRecordTypeTable = 3;
    frontendCountdownState = 0x17;
    frontendRequestSelectorState = 0;
    fairyProgress = 0x1A;
    break;
  case 24:
    {
      u16* countdown = &frontendCountdownState;

      if (*countdown == 0) {
        releaseFrontendOverlay();
        resolveFrontSelection(0x91, 0x3B8000, 0x5D0000, 0x82);
        if (testSharedFlagBit((u32)(countdown + 0x31D), 0x2E) == 0) {
          queueFrontendCue(0x20C);
          setSharedFlagBit((u32)(countdown + 0x31D), 0x2E);
        }
        uiMode = 0;
        fairyProgress = 0;
        break;
      }
      *countdown = *countdown - 1;
    }
    break;
  case 28:
    setFrontLocalMode(8);
    renderPairXState = 0x308000;
    D_8014930C = 0x638000;
    fairyProgress = 0x1F;
    break;
  case 29:
    if (frontModeGateState == 0) {
      u8* slot;
      u8 result;

      setFrontLocalMode(9);
      result = findFreeRecord();
      slot = &scratchpadTypeFlagsTable;
      *slot = result;
      if (result != 0xFF) {
        recordTable[*slot * 0x74] = 1;
        frontEntryHandlerState[*slot * 0x74] = 0x3E;
      }
      fairyProgress = 0x20;
    }
    break;
  case 30:
    if (viewGateState == 0) {
      frontendCountdownState = 0x1E;
      fairyProgress = 0x21;
    }
    break;
  case 31:
    {
      u16* countdown = &frontendCountdownState;

      if (*countdown == 0) {
        fairyProgress = 0x22;
      } else {
        *countdown = *countdown - 1;
      }
    }
    break;
  case 32:
    setSharedFlagBit((u32)&exeFlagBank, 0x2D);
    resolveFrontSelection(0x91, 0xA0000, 0x630000, 0x80);
    fairyProgress = 0x23;
    break;
  case 33:
    if (frontModeGateState == 0) {
      frontendCountdownState = 0x5A;
      fairyProgress = 0x24;
    }
    break;
  case 34:
    {
      u16* countdown = &frontendCountdownState;

      if (*countdown == 0) {
        resolveFrontSelection(0x91, 0x3E0000, 0x5F0000, 1);
        fairyProgress = 0x16;
      } else {
        *countdown = *countdown - 1;
      }
    }
    break;
  }
}
