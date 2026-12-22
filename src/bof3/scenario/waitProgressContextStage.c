#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u8 D_80143BB0;
extern u16 frontModeGateState; /* @source 0x80143C40 */
extern s32 viewOriginXState; /* @source 0x80143F7C */
extern s32 D_80143F80;
extern u16 D_80143F86;
extern u8 recordTable[];
extern u8 frontSelectionState; /* @source 0x80145029 */
extern u32 D_80145548;
extern u16 D_80146258;
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern s32 sharedPositionYState; /* @source 0x80145EC8 */
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern u32 renderPairXState; /* @source 0x80149308 */
extern u32 D_8014930C;
extern u16 viewScaleState;
extern u8 viewGateState;
extern u8 D_80181BD8;
extern u8 D_80181EBA[];
extern u8 D_80181EBB[];
extern u8 g_ScenarioProgress;

s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_80154FD8(u32 arg0);
s32 findFreeRecord(void);
void func_801BE1B0(u32 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void func_8015D404(u8 arg0, u8 arg1);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void startFrontendAction(u32 arg0); /* @source 0x80150224 */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
void func_80161D20(u32 arg0);
void func_80161D74(u32 arg0);
void func_80161FDC(u32 arg0);
s32 func_80162D00(void);
void func_801992B8(void);
void func_8014B87C(u16 countdown);
void func_801C7A54(s32 arg0);
extern void dispatchSoundCue(u32 cue_id);

/* @source 0x801FB270
 * @behavior Entry 3 of the overlay progress-handler table at D_801FE970 (outer
 * table entry 6 at 0x801FE964) that callProgressHandler indexes with D_80146872,
 * driving the shared sub-state byte D_80146875 through its nineteen-value switch
 * at 0x801F6C3C. Sub-state 0 clears progress, runs func_801BE1B0(6), copies the
 * sharedPositionXState/sharedPositionYState pair into renderPairXState/D_8014930C and the D_80181BD8 byte
 * shifted left three into viewScaleState, then advances to 1. Sub-state 1, at zero
 * viewGateState, copies the pair into viewOriginXState/D_80143F80, stores the
 * sampleMapHeight answer into D_80143F86 and feeds its signed form to
 * func_80154FD8, raises progress to 1 and advances to 2. Sub-state 2, at
 * progress 5, claims an object index, publishes it at scratchpad 0x1F800000 and
 * seeds that row of the 0x74-byte table at recordTable (+0 = 1, +5 = 0x51,
 * +1 = 0, word 0x158000 at +0x34, word 0x418000 at +0x38 and the shifted
 * sampleMapHeight answer at +0x3C), then advances to 3. Sub-state 3, at progress
 * 6, arms countdown frontStepCountdownState with 0x20, advances to 4 and starts
 * func_8015D4F8 through D_80181EBA/D_80181EBB with 0x64 and 0x20; sub-state 4
 * decrements the countdown, and at zero runs func_801BFE34(0x1C8000, 0x418000,
 * 0x20), raises progress, runs func_8015D404 with the selection pair and
 * advances to 5; sub-state 5, at progress 0xB, arms the countdown with 0x61 and
 * advances to 6; sub-state 6 decrements the countdown, and at zero re-arms it
 * with 0x20, advances to 7 and raises progress; sub-state 7 decrements the
 * countdown and at zero advances to 8; sub-state 8 dispatches sound cue 0x20A
 * and advances to 9; sub-state 9, at zero gate frontModeGateState, raises progress and
 * advances to 0xA; sub-state 0xA, at progress 0x17, clears D_8014832E, runs
 * func_80161D20(0x6C) and startFrontendAction(0x12), arms D_80143BB0 to 2 and
 * advances to 0xB; sub-state 0xB, unless D_80143BB0 reads 2, sets D_8014832E
 * to 0x1F, runs func_80161D74(0x6C), dispatches sound cue 0x20B, raises
 * progress and advances to 0xC; sub-state 0xC, at progress 0x19, runs
 * func_801C7A54(0x20) and advances to 0xD. Sub-state 0xD is absent (default
 * exit). Sub-state 0xE runs func_80161FDC(0x255), polls func_80162D00() while
 * zero through func_801992B8() and func_8014B87C(1), runs func_801BE1B0(7),
 * advances to 0xF and raises progress; sub-state 0xF, at progress 0x23, claims
 * an object index, publishes it at 0x1F800000 and seeds its row (+0 = 1,
 * +5 = 0x63) before arming the countdown with 0x3C and advancing to 0x10;
 * sub-state 0x10 decrements the countdown, and at zero runs
 * activateFrontendSelection(0x6D, 0x64, 0x10), re-arms the countdown with 0xA, advances to
 * 0x11 and raises progress; sub-state 0x11 decrements the countdown and at zero
 * advances to 0x12; sub-state 0x12, at zero progress, sets bits 3 and 0x10 of
 * D_80145548, sets flag 4 of D_8014686C, clears bit 3 of D_80146258, runs
 * releaseFrontendOverlay() and returns the overlay to handler 0 by clearing D_80146874
 * and D_80146875. It takes no arguments, returns nothing, and its 0x18-byte
 * frame keeps $ra and $s0.
 * Name evidence: follows the accepted exact siblings waitProgressSelectorContext
 * (same progress dispatch, D_80146875 sub-state and selection helpers) and
 * stateObjectRowsFlag/runGatedSubstatesObject for the row and countdown shapes;
 * stored literals are this span's own immediates.
 * @status exact
 * @match 100.00
 * @residual none
 */
void waitProgressContextStage(void) {
  switch (D_80146875) {
    case 0:
      *PSX_PTR(u32, 0x80146864u) = 0;
      func_801BE1B0(6);
      renderPairXState = sharedPositionXState;
      D_8014930C = sharedPositionYState;
      viewScaleState = D_80181BD8 << 3;
      D_80146875 = 1;
      break;

    case 1:
      if (viewGateState != 0u) {
        break;
      }

      viewOriginXState = renderPairXState;
      D_80143F80 = D_8014930C;
      D_80143F86 = sampleMapHeight(renderPairXState, D_8014930C);
      func_80154FD8((s16)sampleMapHeight(renderPairXState, D_8014930C));
      g_ScenarioProgress = 1;
      D_80146875 = 2;
      break;

    case 2: {
      u8 object_index;
      u8* row;

      if (g_ScenarioProgress != 5u) {
        break;
      }

      object_index = findFreeRecord();
      scratchpadTypeFlagsTable = object_index;
      if (object_index != 0xffu) {
        row = &recordTable[(u32)object_index * 0x74u];
        *(s32*)(row + 0x34) = 0x158000;
        row[0] = 1;
        row[5] = 0x51;
        row[1] = 0;
        *(s32*)(row + 0x38) = 0x418000;
        *(s32*)(row + 0x3c) =
            (sampleMapHeight(*(s32*)(row + 0x34), 0x418000) << 16);
      }

      D_80146875 = 3;
      break;
    }

    case 3:
      if (g_ScenarioProgress != 6u) {
        break;
      }

      frontStepCountdownState = 0x20;
      D_80146875 = 4;
      func_8015D4F8(D_80181EBA[(u32)frontSelectionState * 4u],
                    D_80181EBB[(u32)frontSelectionState * 4u], 0x64, 0x20);
      break;

    case 4: {
      u16* count;
      u16 value;
      u8* progress;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      progress = &g_ScenarioProgress;
      *progress = *progress + 1;
      func_801BFE34(0x1c8000, 0x418000, 0x20);
      func_8015D404(D_80181EBA[(u32)frontSelectionState * 4u],
                    D_80181EBB[(u32)frontSelectionState * 4u]);
      D_80146875 = 5;
      break;
    }

    case 5:
      if (g_ScenarioProgress != 0xbu) {
        break;
      }

      frontStepCountdownState = 0x61;
      D_80146875 = 6;
      break;

    case 6: {
      u16* count;
      u16 value;
      u8* progress;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      *count = 0x20;
      progress = &g_ScenarioProgress;
      D_80146875 = 7;
      *progress = *progress + 1;
      break;
    }

    case 7: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      D_80146875 = 8;
      break;
    }

    case 8:
      dispatchSoundCue(0x20a);
      D_80146875 = 9;
      break;

    case 9:
      if (frontModeGateState != 0u) {
        break;
      }

      {
        u8* progress = &g_ScenarioProgress;

        D_80146875 = 0xa;
        *progress = *progress + 1;
      }
      break;

    case 10:
      if (g_ScenarioProgress != 0x17u) {
        break;
      }

      D_8014832E = 0;
      func_80161D20(0x6c);
      startFrontendAction(0x12);
      D_80143BB0 = 2;
      D_80146875 = 0xb;
      break;

    case 11:
      if (D_80143BB0 == 2u) {
        break;
      }

      D_8014832E = 0x1f;
      func_80161D74(0x6c);
      dispatchSoundCue(0x20b);
      {
        u8* progress = &g_ScenarioProgress;

        D_80146875 = 0xc;
        *progress = *progress + 1;
      }
      break;

    case 12:
      if (g_ScenarioProgress != 0x19u) {
        break;
      }

      func_801C7A54(0x20);
      D_80146875 = 0xd;
      break;

    case 14:
      func_80161FDC(0x255);
      while (func_80162D00() == 0) {
        func_801992B8();
        func_8014B87C(1);
      }

      func_801BE1B0(7);
      {
        u8* progress = &g_ScenarioProgress;

        D_80146875 = 0xf;
        *progress = *progress + 1;
      }
      break;

    case 15: {
      u8 object_index;
      u8* row;

      if (g_ScenarioProgress != 0x23u) {
        break;
      }

      object_index = findFreeRecord();
      scratchpadTypeFlagsTable = object_index;
      if (object_index != 0xffu) {
        row = &recordTable[(u32)object_index * 0x74u];
        row[0] = 1;
        row[5] = 0x63;
      }

      frontStepCountdownState = 0x3c;
      D_80146875 = 0x10;
      break;
    }

    case 16: {
      u16* count;
      u16 value;
      u8* progress;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      activateFrontendSelection(0x6d, 0x64, 0x10);
      *count = 0xa;
      progress = &g_ScenarioProgress;
      D_80146875 = 0x11;
      *progress = *progress + 1;
      break;
    }

    case 17: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count;
      *count = value - 1;
      if (value != 0u) {
        break;
      }

      D_80146875 = 0x12;
      break;
    }

    case 18:
      if (g_ScenarioProgress != 0u) {
        break;
      }

      setSharedFlagBit((u32)&D_80145548, 3);
      setSharedFlagBit((u32)&D_80145548, 0x10);
      setSharedFlagBit(D_8014686C, 4);
      D_80146258 &= 0xfff7u;
      releaseFrontendOverlay();
      D_80146874 = 0;
      D_80146875 = 0;
      break;
  }
}
