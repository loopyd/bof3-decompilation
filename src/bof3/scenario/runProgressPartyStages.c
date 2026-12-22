#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u8 D_80143BB0;
extern u16 frontModeGateState; /* @source 0x80143C40 */
extern s32 viewOriginXState; /* @source 0x80143F7C */
extern s32 D_80143F80;
extern u8 D_80143F1F;
extern u8 recordTable[];
extern u8 fieldRecordFlagTable[]; /* @source 0x8014496F */
extern u8 inputRecordFlagTable[]; /* @source 0x80144974 */
extern u8 characterRecordHpTable[]; /* @source 0x8014497C */
extern u8 frontSelectionState; /* @source 0x80145029 */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern s32 sharedPositionYState; /* @source 0x80145EC8 */
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern u8 D_80148660;
extern u32 renderPairXState; /* @source 0x80149308 */
extern u32 D_8014930C;
extern u16 viewScaleState;
extern u8 viewGateState;
extern u8 D_80181B14;
extern u8 D_80181B17;
extern u8 D_80181BD9;
extern u8 D_80181EBA[];
extern u8 D_80181EBB[];
extern u8 g_ScenarioProgress;

void func_801BE1B0(u32 arg0);
void func_80166F3C(u32 arg0, u32 arg1, u32 arg2);
void func_80166F84(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
s32 func_80162D00(void);
s32 findFreeRecord(void);
void dispatchSceneHandler(u32 arg0); /* @source 0x801C1DF0 */
void triggerFrontendSelectionCue(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161CD0 */
void startFrontendAction(u32 arg0); /* @source 0x80150224 */
void exp10000RecalcLevelRebuild(void);
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void func_801C7A54(s32 arg0);
void func_80161B24(u32 arg0, u32 arg1, u32 arg2);
void func_801636A0(u32 arg0, u32 arg1);
s32 func_80163EA0(void);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_80154FD8(u32 arg0);
void func_80153DE8(void);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void func_801A78F8(void);
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
extern void dispatchSoundCue(u32 cue_id);

/* @source 0x801FD704
 * @behavior Entry 11 of the overlay progress-handler table at D_801FE970 (outer
 * table entry 14 at 0x801FE964) that callProgressHandler indexes with D_80146872,
 * driving the shared sub-state byte D_80146875 through the 101-value switch at
 * 0x801F6DB4; sub-state 11 and 22 through 99 are absent (default exit).
 * Sub-state 0 runs func_801BE1B0(0), func_80166F3C(7, 8, 4) and advances to 1;
 * sub-state 1, at progress 1, loads both the renderPairXState/D_8014930C and
 * viewOriginXState/D_80143F80 vector pairs with 0x170000 and 0xF0000, advances to 2 and
 * arms viewScaleState with D_80181BD9 shifted left three; sub-state 2, when
 * func_80162D00() is nonzero and viewGateState is zero, claims an object index
 * through findFreeRecord, publishes it at scratchpad 0x1F800000 and seeds that
 * row of the 0x74-byte table at recordTable (+0 = 1, +5 = 0x5F, +1 = 8), then
 * arms countdown frontStepCountdownState with 0x10 and advances to 0x64; sub-state 0x64
 * decrements the countdown and at zero runs func_80166F84(7, 8, 4, 0), advances
 * to 3 and raises progress; sub-state 3, at progress 3 and nonzero
 * func_80162D00(), runs dispatchSceneHandler(5) and func_801BE1B0(1), advances to 4
 * and raises progress; sub-state 4, at progress 8, claims an object index,
 * publishes it at 0x1F800000 and seeds its row (+0 = 1, +5 = 0x60, +1 = 0),
 * dispatches sound cue 0x200, arms the countdown with 0xC and advances to 5;
 * sub-state 5 decrements the countdown and at zero advances to 6 and raises
 * progress; sub-state 6, at progress 0x17, clears D_8014832E, calls
 * triggerFrontendSelectionCue(frontSelectionState, 0x64, 0x20) and startFrontendAction(9), arms D_80143BB0
 * to 2 and advances to 7; sub-state 7, unless D_80143BB0 reads 2, runs
 * exp10000RecalcLevelRebuild(), arms D_80143BB0 to 6, sets bit 1 of the
 * D_80181B17 field-record flag byte at fieldRecordFlagTable, sets bit 1 of the
 * D_80181B14 record flag byte, clears the D_80181B14 record halfword at
 * characterRecordHpTable and raises bit 13 of its halfword at inputRecordFlagTable, then advances to
 * 8; sub-state 8, at zero D_80143BB0, sets D_80143BB0 and D_80148660 to 1 and
 * advances to 9; sub-state 9, at zero D_80143BB0, runs func_801BE1B0(2), sets
 * D_8014832E to 0x1F, runs setFrontLocalMode(1) and func_801BFE34(0x150000,
 * 0x190000, 0x22) and advances to 0xA; sub-state 0xA, at progress 0x1A, runs
 * func_801C7A54(0x22) and advances to 0xB; sub-state 0xC raises progress, runs
 * func_801BE1B0(3), advances to 0xD and sets flag 0x15 of D_8014686C;
 * sub-state 0xD, at progress 0x1E, runs setFrontLocalMode(0) and advances to 0xE;
 * sub-state 0xE, at zero gate frontModeGateState, clears D_8014832E, runs
 * dispatchSceneHandler(6), seeds resolveFrontSelection(0x2B, 0x110000, 0x170000,
 * 0x84), clears D_80143F1F, arms the countdown with 0x78 and advances to 0xF;
 * sub-state 0xF decrements the countdown and at zero sets D_8014832E to 0x1F,
 * runs func_80161B24(0x73, 0x64, 0x20) and setFrontLocalMode(1), advances to 0x10
 * and raises progress; sub-state 0x10, at progress 0x3A, runs
 * triggerFrontendSelectionCue(frontSelectionState, 0x64, 8) and func_801636A0(3, 1) and advances to
 * 0x11; sub-state 0x11 runs setFrontLocalMode(0) and advances to 0x12 when
 * func_80163EA0()'s low byte is nonzero; sub-state 0x12, at zero gate, clears
 * D_8014832E, runs startFrontendAction(0x22), arms D_80143BB0 to 2 and advances to
 * 0x13; sub-state 0x13, unless D_80143BB0 reads 2, arms D_80143BB0 to 6, sets
 * bit 1 of the D_80181B17 field-record flag byte and clears bit 1 of the
 * D_80181B14 field-record flag byte, then advances to 0x14; sub-state 0x14, at
 * zero D_80143BB0, calls func_80161B24(0x64, 0x64, 0x20), sets D_8014832E to
 * 0x1F, runs setFrontLocalMode(1), copies the sharedPositionXState/sharedPositionYState pair into
 * renderPairXState/D_8014930C, clears progress, runs func_80154FD8 on the signed
 * sampleMapHeight answer and func_80153DE8(), then advances to 0x15; sub-state
 * 0x15, at zero gate, runs releaseFrontendOverlay() and func_801A78F8() and returns the
 * overlay to handler 0 by clearing D_80146874 and D_80146875. It takes no
 * arguments, returns nothing, and its 0x18-byte frame keeps $ra and $s0.
 * Name evidence: follows the accepted exact siblings waitProgressContextStage
 * and waitSelectorContextStage for the progress-handler identity and front
 * selection helpers, and reinitializeAllKeepFlagged/statePrimary7Steps for the
 * fieldRecordFlagTable/inputRecordFlagTable/characterRecordHpTable record-field shapes; stored literals are this
 * span's own immediates.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runProgressPartyStages(void) {
  switch (D_80146875) {
    case 0:
      func_801BE1B0(0);
      func_80166F3C(7, 8, 4);
      D_80146875 = 1;
      break;

    case 1:
      if (g_ScenarioProgress != 1u) {
        break;
      }

      renderPairXState = 0x170000;
      viewOriginXState = 0x170000;
      D_8014930C = 0xf0000;
      D_80143F80 = 0xf0000;
      D_80146875 = 2;
      viewScaleState = D_80181BD9 << 3;
      break;

    case 2: {
      u8 object_index;
      u8* row;

      if (func_80162D00() == 0) {
        break;
      }

      if (viewGateState != 0u) {
        break;
      }

      object_index = findFreeRecord();
      scratchpadTypeFlagsTable = object_index;
      if (object_index != 0xffu) {
        row = &recordTable[(u32)object_index * 0x74u];
        row[0] = 1;
        row[5] = 0x5f;
        row[1] = 8;
      }

      frontStepCountdownState = 0x10;
      D_80146875 = 0x64;
      break;
    }

    case 100: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      func_80166F84(7, 8, 4, 0);
      {
        u8* progress = &g_ScenarioProgress;

        D_80146875 = 3;
        *progress = *progress + 1;
      }
      break;
    }

    case 3: {
      u8* progress = &g_ScenarioProgress;

      if (*progress != 3u) {
        break;
      }

      if (func_80162D00() == 0) {
        break;
      }

      dispatchSceneHandler(5);
      func_801BE1B0(1);
      D_80146875 = 4;
      *progress = *progress + 1;
      break;
    }

    case 4: {
      u8 object_index;
      u8* row;

      if (g_ScenarioProgress != 8u) {
        break;
      }

      object_index = findFreeRecord();
      scratchpadTypeFlagsTable = object_index;
      if (object_index != 0xffu) {
        row = &recordTable[(u32)object_index * 0x74u];
        row[0] = 1;
        row[5] = 0x60;
        row[1] = 0;
      }

      dispatchSoundCue(0x200);
      frontStepCountdownState = 0xc;
      D_80146875 = 5;
      break;
    }

    case 5: {
      u16* count;
      u16 value;
      u8* progress;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      progress = &g_ScenarioProgress;
      D_80146875 = 6;
      *progress = *progress + 1;
      break;
    }

    case 6:
      if (g_ScenarioProgress != 0x17u) {
        break;
      }

      D_8014832E = 0;
      triggerFrontendSelectionCue(frontSelectionState, 0x64, 0x20);
      startFrontendAction(9);
      D_80143BB0 = 2;
      D_80146875 = 7;
      break;

    case 7: {
      u8* mode = &D_80143BB0;
      s32 offset17;
      s32 offset14a;
      s32 offset14c;

      if (*mode == 2u) {
        break;
      }

      exp10000RecalcLevelRebuild();
      *mode = 6;
      offset17 = (u32)D_80181B17 * 0xa4u;
      fieldRecordFlagTable[offset17] = fieldRecordFlagTable[offset17] | 2;
      offset14a = (u32)D_80181B14 * 0xa4u;
      fieldRecordFlagTable[offset14a] = fieldRecordFlagTable[offset14a] | 2;
      *(u16*)(characterRecordHpTable + (u32)D_80181B14 * 0xa4u) = 0;
      offset14c = (u32)D_80181B14 * 0xa4u;
      *(u16*)(inputRecordFlagTable + offset14c) =
          *(u16*)(inputRecordFlagTable + offset14c) | 0x6000;
      D_80146875 = 8;
      break;
    }

    case 8: {
      u8* mode = &D_80143BB0;

      if (*mode != 0u) {
        break;
      }

      *mode = 1;
      D_80148660 = 1;
      D_80146875 = 9;
      break;
    }

    case 9:
      if (D_80143BB0 != 0u) {
        break;
      }

      func_801BE1B0(2);
      D_8014832E = 0x1f;
      setFrontLocalMode(1);
      func_801BFE34(0x150000, 0x190000, 0x22);
      D_80146875 = 0xa;
      break;

    case 10:
      if (g_ScenarioProgress != 0x1au) {
        break;
      }

      func_801C7A54(0x22);
      D_80146875 = 0xb;
      break;

    case 12: {
      u8* progress = &g_ScenarioProgress;

      *progress = *progress + 1;
      func_801BE1B0(3);
      D_80146875 = 0xd;
      setSharedFlagBit(D_8014686C, 0x15);
      break;
    }

    case 13:
      if (g_ScenarioProgress != 0x1eu) {
        break;
      }

      setFrontLocalMode(0);
      D_80146875 = 0xe;
      break;

    case 14:
      if (frontModeGateState != 0u) {
        break;
      }

      D_8014832E = 0;
      dispatchSceneHandler(6);
      resolveFrontSelection(0x2b, 0x110000, 0x170000, 0x84);
      D_80143F1F = 0xff;
      frontStepCountdownState = 0x78;
      D_80146875 = 0xf;
      break;

    case 15: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      D_8014832E = 0x1f;
      func_80161B24(0x73, 0x64, 0x20);
      setFrontLocalMode(1);
      {
        u8* progress = &g_ScenarioProgress;

        D_80146875 = 0x10;
        *progress = *progress + 1;
      }
      break;
    }

    case 16:
      if (g_ScenarioProgress != 0x3au) {
        break;
      }

      triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
      func_801636A0(3, 1);
      D_80146875 = 0x11;
      break;

    case 17:
      if ((func_80163EA0() & 0xff) == 0) {
        break;
      }

      setFrontLocalMode(0);
      D_80146875 = 0x12;
      break;

    case 18:
      if (frontModeGateState != 0u) {
        break;
      }

      D_8014832E = 0;
      startFrontendAction(0x22);
      D_80143BB0 = 2;
      D_80146875 = 0x13;
      break;

    case 19: {
      u8* mode = &D_80143BB0;
      s32 offset;

      if (*mode == 2u) {
        break;
      }

      *mode = 6;
      offset = (u32)D_80181B17 * 0xa4u;
      fieldRecordFlagTable[offset] = fieldRecordFlagTable[offset] | 2;
      offset = (u32)D_80181B14 * 0xa4u;
      fieldRecordFlagTable[offset] = fieldRecordFlagTable[offset] & 0xfd;
      D_80146875 = 0x14;
      break;
    }

    case 20:
      if (D_80143BB0 != 0u) {
        break;
      }

      func_80161B24(0x64, 0x64, 0x20);
      D_8014832E = 0x1f;
      setFrontLocalMode(1);
      {
        u32* context_x = &renderPairXState;
        *context_x = sharedPositionXState;
      }
      {
        s32* context_y = &D_8014930C;
        *context_y = sharedPositionYState;
      }
      g_ScenarioProgress = 0;
      func_80154FD8((s16)sampleMapHeight(renderPairXState, D_8014930C));
      func_80153DE8();
      D_80146875 = 0x15;
      break;

    case 21:
      if (frontModeGateState != 0u) {
        break;
      }

      releaseFrontendOverlay();
      func_801A78F8();
      D_80146874 = 0;
      D_80146875 = 0;
      break;
  }
}
