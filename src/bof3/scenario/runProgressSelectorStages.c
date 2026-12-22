#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u8 D_80143BB0;
extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
extern u8 D_80143F1F;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD */
extern u8 frontEntryValueTable[]; /* @source 0x80143FD1 */
extern u8 entryOriginXTable[]; /* @source 0x8014402C */
extern u8 entryOriginYTable[]; /* @source 0x80144030 */
extern u8 entryOriginZTable[]; /* @source 0x80144034 */
extern u8 D_80144F5D;
extern u8 D_80144F5E;
extern u8 frontSelectionState; /* @source 0x80145029 */
extern u32 D_80146004;
extern u32 D_80146008;
extern u16 progressMapHeightState; /* @source 0x8014600E */
extern u16 D_80146258;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
typedef struct ScenaSelectorRow {
  u8 pad_00[0x34];
  s32 word_34;
  s32 word_38;
  u8 pad_3c[0x5c];
} ScenaSelectorRow;
extern ScenaSelectorRow workRecordTable[]; /* @source 0x80146888 @kind data */
extern ScenaSelectorRow* workRecordPointerState; /* @source 0x80148208 */
extern u8 D_8014832E;
extern u16 D_801490A8;
extern s16 D_801492D8;
extern s16 D_801492DA;
extern u8 D_80181EBA[];
extern u8 D_80181EBB[];
extern u8 D_801FEA6C; /* @source 0x801FEA6C @kind data */
extern u8 D_801FEA70; /* @source 0x801FEA70 @kind data */
extern u8 D_801FEA7C[]; /* @source 0x801FEA7C @kind data */
extern s32 effectSlotPairState; /* @source 0x801FEA74 @kind data */
extern s32 D_801FEA78; /* @source 0x801FEA78 @kind data */
extern u8 g_ScenarioProgress;

s32 findFreeRecord(void);
void startFrontendAction(u32 arg0); /* @source 0x80150224 */
void func_80161B24(u32 arg0, u32 arg1, u32 arg2);
void triggerFrontendSelectionCue(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161CD0 */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void setSharedFlagBit(u32 arg0, s32 arg1);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void releaseFrontendOverlay(void);
void func_801BE1B0(u32 arg0);
void dispatchSceneHandler(u32 arg0); /* @source 0x801C1DF0 */
void func_801C1E3C(u32 arg0);
void func_801C601C(u32 arg0);
void claimActivateBothTemplates(void);
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
extern void dispatchSoundCue(u32 cue_id);

/* @source 0x801FC45C
 * @behavior Entry 8 of the overlay progress-handler table at D_801FE970 (outer
 * table entry 11 at 0x801FE964) that callProgressHandler indexes with D_80146872,
 * driving the shared sub-state byte D_80146875 through its twenty-eight-value
 * switch at 0x801F6D24; sub-states 9 and 15 through 19 are absent (default
 * exit). Sub-state 0, at zero gate frontModeGateState, runs resolveFrontSelection(0xB,
 * 0x138000, 0x238000, 0x84), sets frontRequestKindState/pendingEntryModeState/D_80143F1F to 0xFF and
 * advances to 1; sub-state 1, at zero gate, runs startFrontendAction(0x27), arms
 * D_80143BB0 to 2 and advances to 2; sub-state 2, unless D_80143BB0 reads 2,
 * sets D_8014832E to 0x1F, runs func_80161B24(0xC, 0x64, 0x20) and
 * setFrontLocalMode(1) and advances to 3; sub-state 3, at zero gate, sets progress
 * byte 1 and advances to 4; sub-state 4, at progress 2, claims an object index,
 * publishes it at D_801FEA6C and seeds that row of the 0x74-byte table at
 * recordTable (+0 = 1, +5 = 0x13, word -0x44C at +0x64, word 0x124 at +0x6C,
 * byte 0x40 at +9 and the signed D_801492DA halfword at +0x68) and advances to
 * 5; sub-state 5, at progress 5, runs setFrontLocalMode(6) and advances to 6;
 * sub-state 6, at zero gate, clears D_8014832E and advances to 7; sub-state 7,
 * unless D_80143BB0 reads 2, sets flag 0xC through setSharedFlagBit(D_8014686C,
 * 0xC), runs resolveFrontSelection(0xC, effectSlotPairState, D_801FEA78,
 * D_801FEA70), sets pendingEntryModeState and frontRequestKindState to 0xFF and advances to 8;
 * sub-state 8, at zero gate, returns unless D_80143BB0 reads 5, then runs
 * setFrontLocalMode(1), sets D_8014832E to 0x1F, clears progress, runs
 * releaseFrontendOverlay() and returns the overlay to handler 0. Sub-state 0xA decrements
 * the countdown frontStepCountdownState and at zero runs releaseFrontendOverlay() and
 * func_801BE1B0(0) and advances to 0xB; sub-state 0xB, at progress 2, seeds an
 * object row (+0 = 1, +5 = 0x13, signed D_801492D8 at +0x64, word 0x2B0 at
 * +0x6C, byte 0x20 at +9 and signed D_801492DA at +0x68), then advances to
 * 0xC, arms the countdown with 0x20 and starts func_8015D4F8 with the selection
 * pair and 0x64/0x20; sub-state 0xC decrements the countdown and at zero runs
 * triggerFrontendSelectionCue(frontSelectionState, 0x64, 0x20), dispatches sound cue 0x201, advances
 * to 0xD and raises progress; sub-state 0xD, at progress 6, seeds an object row
 * (+0 = 1, +5 = 0x13, signed D_801492D8 at +0x64, word 0x200 at +0x6C, byte
 * 0x20 at +9 and signed D_801492DA at +0x68) and advances to 0xE; sub-state 0xE
 * returns while bit 0 of the D_801FEA6C row flag is set, otherwise raises bit 5
 * of D_80146258, raises progress, copies D_80144F5D/D_80144F5E into
 * D_801FEA7C, runs func_801C1E3C(0), runs claimActivateBothTemplates() and
 * advances to 0xF. Sub-state 0x14 runs func_801BE1B0(1) and advances to 0x15;
 * sub-state 0x15, at progress 0xA, seeds an object row (+0 = 1, +5 = 0x13,
 * signed D_801492D8 at +0x64, word 0x13A at +0x6C, byte 0x40 at +9 and signed
 * D_801492DA at +0x68) and advances to 0x16; sub-state 0x16, at progress 0x12,
 * seeds a row (+0 = 1, +5 = 0x13, word -0x2AA at +0x64, word 0x360 at +0x6C,
 * byte 0x20 at +9 and signed D_801492DA at +0x68), runs func_801C601C(0),
 * advances to 0x17 and raises bit 3 of D_80146258; sub-state 0x17, at progress
 * 0x16, seeds a row (+0 = 1, +5 = 0x13, word -0x2AA at +0x64, word 0x200 at
 * +0x6C, byte 0x20 at +9 and signed D_801492DA at +0x68) and advances to 0x18;
 * sub-state 0x18, at progress 0x1A, runs releaseFrontendOverlay(), calls
 * triggerFrontendSelectionCue(frontSelectionState, 0x64, 8) and setSharedFlagBit(D_8014686C, 0xD), arms
 * the countdown with 0x3C and advances to 0x19; sub-state 0x19 decrements the
 * countdown and at zero runs func_80161B24(D_80143F1F, 0x64, 8) and advances to
 * 0x1A; sub-state 0x1A, at D_801490A8 = 0xE and D_80143BB0 = 2, computes the
 * record index (workRecordPointerState - workRecordTable) / 0x98 into D_801FEA70, copies the
 * selected record's +0x34 and +0x38 words into effectSlotPairState and
 * D_801FEA78, runs func_801BE1B0(2) and advances to 0x1B; sub-state 0x1B, at
 * zero progress, sets flag 0xE of D_8014686C, clears bit 5 of D_80146258,
 * clears byte 0 of that indexed workRecordTable record, runs dispatchSceneHandler(2),
 * copies D_801FEA7C bytes to D_80144F5D/D_80144F5E and the saved pair to
 * D_80146004/D_80146008, stores sampleMapHeight(effectSlotPairState,
 * D_801FEA78) into progressMapHeightState and returns the overlay to handler 0. It takes no
 * arguments, returns nothing and its 0x18-byte frame keeps $ra.
 * Name evidence: follows the accepted exact siblings waitProgressSelectorContext
 * and runGatedSubstatesObject for the progress-handler identity, selection
 * helpers and object-row shapes, and claimActivateBothTemplates for the
 * effect-slot pair words; stored literals are this span's own immediates.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runProgressSelectorStages(void) {
  switch (D_80146875) {
    case 0:
      if (frontModeGateState != 0u) {
        break;
      }

      resolveFrontSelection(0xb, 0x138000, 0x238000, 0x84);
      frontRequestKindState = 0xff;
      pendingEntryModeState = 0xff;
      D_80143F1F = 0xff;
      D_80146875 = 1;
      break;

    case 1:
      if (frontModeGateState != 0u) {
        break;
      }

      startFrontendAction(0x27);
      D_80143BB0 = 2;
      D_80146875 = 2;
      break;

    case 2:
      if (D_80143BB0 == 2u) {
        break;
      }

      D_8014832E = 0x1f;
      func_80161B24(0xc, 0x64, 0x20);
      setFrontLocalMode(1);
      D_80146875 = 3;
      break;

    case 3:
      if (frontModeGateState != 0u) {
        break;
      }

      g_ScenarioProgress = 1;
      D_80146875 = 4;
      break;

    case 4: {
      u8 object_index;
      u32 offset;

      if (g_ScenarioProgress != 2u) {
        break;
      }

      object_index = findFreeRecord();
      D_801FEA6C = object_index;
      if (object_index != 0xffu) {
        recordTable[(u32)object_index * 0x74u] = 1;
        frontEntryHandlerState[(u32)D_801FEA6C * 0x74u] = 0x13;
        offset = (u32)D_801FEA6C * 0x74u;
        *(s32*)(entryOriginXTable + offset) = -0x44c;
        *(s32*)(entryOriginYTable + offset) = (s32)D_801492DA;
        *(s32*)(entryOriginZTable + offset) = 0x124;
        frontEntryValueTable[offset] = 0x40;
      }

      D_80146875 = 5;
      break;
    }

    case 5:
      if (g_ScenarioProgress != 5u) {
        break;
      }

      setFrontLocalMode(6);
      D_80146875 = 6;
      break;

    case 6:
      if (frontModeGateState != 0u) {
        break;
      }

      D_8014832E = 0;
      D_80146875 = 7;
      break;

    case 7:
      if (D_80143BB0 == 2u) {
        break;
      }

      setSharedFlagBit(D_8014686C, 0xc);
      resolveFrontSelection(0xc, effectSlotPairState, D_801FEA78, D_801FEA70);
      pendingEntryModeState = 0xff;
      frontRequestKindState = 0xff;
      D_80146875 = 8;
      break;

    case 8:
      if (frontModeGateState != 0u) {
        break;
      }

      if (D_80143BB0 == 5u) {
        break;
      }

      setFrontLocalMode(1);
      D_8014832E = 0x1f;
      g_ScenarioProgress = 0;
      releaseFrontendOverlay();
      D_80146874 = 0;
      D_80146875 = 0;
      break;

    case 10: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      releaseFrontendOverlay();
      func_801BE1B0(0);
      D_80146875 = 0xb;
      break;
    }

    case 11: {
      u8 object_index;
      u32 offset;

      if (g_ScenarioProgress != 2u) {
        break;
      }

      object_index = findFreeRecord();
      D_801FEA6C = object_index;
      if (object_index != 0xffu) {
        recordTable[(u32)object_index * 0x74u] = 1;
        frontEntryHandlerState[(u32)D_801FEA6C * 0x74u] = 0x13;
        offset = (u32)D_801FEA6C * 0x74u;
        *(s32*)(entryOriginXTable + offset) = (s32)D_801492D8;
        *(s32*)(entryOriginYTable + offset) = (s32)D_801492DA;
        *(s32*)(entryOriginZTable + offset) = 0x2b0;
        frontEntryValueTable[offset] = 0x20;
        D_80146875 = 0xc;
        frontStepCountdownState = 0x20;
        func_8015D4F8(D_80181EBA[(u32)frontSelectionState * 4u],
                      D_80181EBB[(u32)frontSelectionState * 4u], 0x64, 0x20);
      }
      break;
    }

    case 12: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      triggerFrontendSelectionCue(frontSelectionState, 0x64, 0x20);
      dispatchSoundCue(0x201);
      {
        u8* progress = &g_ScenarioProgress;

        D_80146875 = 0xd;
        *progress = *progress + 1;
      }
      break;
    }

    case 13: {
      u8 object_index;
      u32 offset;

      if (g_ScenarioProgress != 6u) {
        break;
      }

      object_index = findFreeRecord();
      D_801FEA6C = object_index;
      if (object_index == 0xffu) {
        break;
      }

      recordTable[(u32)object_index * 0x74u] = 1;
      frontEntryHandlerState[(u32)D_801FEA6C * 0x74u] = 0x13;
      offset = (u32)D_801FEA6C * 0x74u;
      *(s32*)(entryOriginXTable + offset) = (s32)D_801492D8;
      *(s32*)(entryOriginYTable + offset) = (s32)D_801492DA;
      *(s32*)(entryOriginZTable + offset) = 0x200;
      frontEntryValueTable[offset] = 0x20;
      D_80146875 = 0xe;
      break;
    }

    case 14:
      if ((recordTable[(u32)D_801FEA6C * 0x74u] & 1u) != 0u) {
        break;
      }

      D_80146258 |= 0x20u;
      {
        u8* progress = &g_ScenarioProgress;

        *progress = *progress + 1;
      }
      D_801FEA7C[0] = D_80144F5D;
      D_801FEA7C[1] = D_80144F5E;
      func_801C1E3C(0);
      claimActivateBothTemplates();
      D_80146875 = 0xf;
      break;

    case 20:
      func_801BE1B0(1);
      D_80146875 = 0x15;
      break;

    case 21: {
      u8 object_index;
      u32 offset;

      if (g_ScenarioProgress != 0xau) {
        break;
      }

      object_index = findFreeRecord();
      D_801FEA6C = object_index;
      if (object_index == 0xffu) {
        break;
      }

      recordTable[(u32)object_index * 0x74u] = 1;
      frontEntryHandlerState[(u32)D_801FEA6C * 0x74u] = 0x13;
      offset = (u32)D_801FEA6C * 0x74u;
      *(s32*)(entryOriginXTable + offset) = (s32)D_801492D8;
      *(s32*)(entryOriginYTable + offset) = (s32)D_801492DA;
      *(s32*)(entryOriginZTable + offset) = 0x13a;
      frontEntryValueTable[offset] = 0x40;
      D_80146875 = 0x16;
      break;
    }

    case 22: {
      u8 object_index;
      u32 offset;

      if (g_ScenarioProgress != 0x12u) {
        break;
      }

      object_index = findFreeRecord();
      D_801FEA6C = object_index;
      if (object_index == 0xffu) {
        break;
      }

      recordTable[(u32)object_index * 0x74u] = 1;
      frontEntryHandlerState[(u32)D_801FEA6C * 0x74u] = 0x13;
      offset = (u32)D_801FEA6C * 0x74u;
      *(s32*)(entryOriginXTable + offset) = -0x2aa;
      *(s32*)(entryOriginYTable + offset) = (s32)D_801492DA;
      *(s32*)(entryOriginZTable + offset) = 0x360;
      frontEntryValueTable[offset] = 0x20;
      func_801C601C(0);
      D_80146875 = 0x17;
      D_80146258 |= 8u;
      break;
    }

    case 23: {
      u8 object_index;
      u32 offset;

      if (g_ScenarioProgress != 0x16u) {
        break;
      }

      object_index = findFreeRecord();
      D_801FEA6C = object_index;
      if (object_index == 0xffu) {
        break;
      }

      recordTable[(u32)object_index * 0x74u] = 1;
      frontEntryHandlerState[(u32)D_801FEA6C * 0x74u] = 0x13;
      offset = (u32)D_801FEA6C * 0x74u;
      *(s32*)(entryOriginXTable + offset) = -0x2aa;
      *(s32*)(entryOriginYTable + offset) = (s32)D_801492DA;
      *(s32*)(entryOriginZTable + offset) = 0x200;
      frontEntryValueTable[offset] = 0x20;
      D_80146875 = 0x18;
      break;
    }

    case 24:
      if (g_ScenarioProgress != 0x1au) {
        break;
      }

      releaseFrontendOverlay();
      triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
      setSharedFlagBit(D_8014686C, 0xd);
      frontStepCountdownState = 0x3c;
      D_80146875 = 0x19;
      break;

    case 25: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      func_80161B24(D_80143F1F, 0x64, 8);
      D_80146875 = 0x1a;
      break;
    }

    case 26: {
      ScenaSelectorRow* record;

      if (D_801490A8 != 0xeu) {
        break;
      }

      if (D_80143BB0 != 2u) {
        break;
      }

      record = workRecordPointerState;
      D_801FEA70 = (u8)(record - workRecordTable);
      effectSlotPairState = record->word_34;
      D_801FEA78 = record->word_38;
      func_801BE1B0(2);
      D_80146875 = 0x1b;
      break;
    }

    case 27:
      if (g_ScenarioProgress != 0u) {
        break;
      }

      setSharedFlagBit(D_8014686C, 0xe);
      D_80146258 &= 0xffdfu;
      ((u8*)workRecordTable)[(u32)D_801FEA70 * 0x98u] = 0;
      dispatchSceneHandler(2);
      D_80144F5D = D_801FEA7C[0];
      D_80144F5E = D_801FEA7C[1];
      D_80146004 = effectSlotPairState;
      D_80146008 = D_801FEA78;
      progressMapHeightState = sampleMapHeight(effectSlotPairState, D_801FEA78);
      D_80146874 = 0;
      D_80146875 = 0;
      break;
  }
}
