#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 D_80143F1F;
extern u8 recordTable[];
extern u8 stampGateRecordId[]; /* @source 0x8014496D */
extern u8 D_801449BC[];
extern u8 D_801449BF[];
extern u8 D_801449C0[];
extern u8 frontSelectionState; /* @source 0x80145029 */
extern u16 D_80146258;
extern u32 D_8014686C;
extern s8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_8014832E;
extern u8 D_80181B17[];
extern u8 D_80181B18;
extern u8 D_80181EBA[];
extern u8 D_80181EBB[];
extern u8 g_ScenarioProgress;

void func_80161B24(u32 arg0, u32 arg1, u32 arg2);
void func_80161D20(u32 arg0);
void func_80161D74(u32 arg0);
void func_80161FDC(u32 arg0);
s32 findFreeRecord(void);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
void func_8015D404(u8 arg0, u8 arg1);
void dispatchSceneHandler(u32 arg0); /* @source 0x801C1DF0 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
extern void dispatchSoundCue(u32 cue_id);

/* @source 0x801FABA0
 * @behavior Entry 1 of the overlay progress-handler table at D_801FE970 (outer
 * table entry 4 at 0x801FE964) that callProgressHandler indexes with the
 * signed byte D_80146872, driving the shared sub-state byte D_80146875 through
 * its thirteen value switch at 0x801F6C04: sub-state 0 decrements the shared
 * countdown frontStepCountdownState, and at zero runs func_80161B24(0x2B, 0x64, 0x40),
 * re-arms the countdown with 0x3C and advances to 1 (falling through into the
 * sub-state 1 decrement); sub-state 1 decrements to zero and moves to 2 while
 * arming style byte D_8014832E to 0x1F and progress byte g_ScenarioProgress to
 * 1. Sub-state 2, at progress 4, claims object index findFreeRecord(), publishes
 * it at scratchpad 0x1F800000 and seeds that row of the 0x74-byte table at
 * recordTable (+0 = 1, +5 = 0x52, +1 = 0, word 0x8E0000 at +0x34, word 0x550000
 * at +0x38 and the shifted sampleMapHeight answer at +0x3C), then re-arms the
 * countdown to 0x3C and advances to 3; sub-state 3, at progress 7, seeds a row
 * with +0 = 1, +5 = 0x52 and +1 = 1 and advances to 4; sub-state 4, at progress
 * 0x10, runs setFrontLocalMode(4) and advances to 5; sub-state 5, at zero gate
 * frontModeGateState, clears D_8014832E, arms the countdown to 0x40, starts the front
 * selection effect func_8015D4F8 through D_80181EBA/D_80181EBB with 0x64 and
 * 0x40 and advances to 6; sub-state 6 decrements the countdown, and at zero
 * calls func_8015D404 with the same selection pair, seeds the 0xA4-byte field
 * record rows of D_80181B17/D_80181B18 (+6D = 7/8, +4F = 0x37/0xC, +52 = 8,
 * +53 = 0x64), runs dispatchSceneHandler(0), seeds resolveFrontSelection(0x20,
 * 0x650000, 0x80000, 1), clears selector error byte D_80143F1F and advances to
 * 7. Sub-state 7, at progress 0x16, runs resolveFrontSelection(0x20, 0x640000,
 * 0x120000, 1), sets D_80143F1F to 0xFF, sets flag 0 and advances to 8;
 * sub-state 8 waits at zero gate frontModeGateState, arms the countdown to 0x1E and
 * advances to 9; sub-state 9 decrements the countdown and at zero dispatches
 * sound cue 0x204, sets D_8014832E to 0x1F, runs setFrontLocalMode(1) and advances
 * to 0xA; sub-state 0xA, at zero gate, sets progress 0x17 and advances to 0xB;
 * sub-state 0xB, at progress 0x1D, runs resolveFrontSelection(0x20, 0x640000,
 * 0x140000, 5), sets flag 1, advances to 0xC and raises bit 5 of D_80146258;
 * sub-state 0xC, at zero gate, runs releaseFrontendOverlay() and returns the overlay to
 * handler 0 by clearing the progress byte and both state bytes. It takes no
 * arguments and returns nothing; its 0x18-byte frame keeps $ra and $s0.
 * Name evidence: follows the accepted exact sibling waitProgressSelectorContext
 * (same progress-handler identity helpers, D_80146875 sub-state byte and
 * object-row seeding) and stateObjectRowsFlag/audioFxObjectRows for the row and
 * selection-call shapes; all stored constants are this span's own immediates.
 * @status exact
 * @match 100.00
 * @residual none
 */
void waitProgressObjectRows(void) {
  switch (D_80146875) {
    case 0: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      func_80161B24(0x2b, 0x64, 0x40);
      *count = 0x3c;
      D_80146875 = 1;
    }

    case 1: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      *count = 0;
      D_80146875 = 2;
      D_8014832E = 0x1f;
      g_ScenarioProgress = 1;
      break;
    }

    case 2: {
      u8 object_index;
      u8* row;

      if (g_ScenarioProgress != 4u) {
        break;
      }

      object_index = findFreeRecord();
      scratchpadTypeFlagsTable = object_index;
      if (object_index != 0xffu) {
        row = &recordTable[(u32)object_index * 0x74u];
        *(s32*)(row + 0x34) = 0x8e0000;
        row[0] = 1;
        row[5] = 0x52;
        row[1] = 0;
        *(s32*)(row + 0x38) = 0x550000;
        *(s32*)(row + 0x3c) =
            (sampleMapHeight(*(s32*)(row + 0x34), 0x550000) << 16);
      }

      frontStepCountdownState = 0x3c;
      D_80146875 = 3;
      break;
    }

    case 3: {
      u8 object_index;
      u8* row;

      if (g_ScenarioProgress != 7u) {
        break;
      }

      object_index = findFreeRecord();
      scratchpadTypeFlagsTable = object_index;
      if (object_index != 0xffu) {
        row = &recordTable[(u32)object_index * 0x74u];
        row[0] = 1;
        row[5] = 0x52;
        row[1] = 1;
      }

      D_80146875 = 4;
      break;
    }

    case 4:
      if (g_ScenarioProgress != 0x10u) {
        break;
      }

      setFrontLocalMode(4);
      D_80146875 = 5;
      break;

    case 5:
      if (frontModeGateState != 0u) {
        break;
      }

      D_8014832E = 0;
      frontStepCountdownState = 0x40;
      func_8015D4F8(D_80181EBA[(u32)frontSelectionState * 4u],
                    D_80181EBB[(u32)frontSelectionState * 4u], 0x64, 0x40);
      D_80146875 = 6;
      break;

    case 6: {
      u16* count;
      u16 value;
      s32 offset;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      func_8015D404(D_80181EBA[(u32)frontSelectionState * 4u],
                    D_80181EBB[(u32)frontSelectionState * 4u]);
      offset = (u32)D_80181B17[0] * 0xa4u;
      stampGateRecordId[offset] = 7;
      offset = (u32)D_80181B17[0] * 0xa4u;
      D_801449BC[offset] = 0x37;
      offset = (u32)D_80181B17[0] * 0xa4u;
      D_801449BF[offset] = 8;
      offset = (u32)D_80181B17[0] * 0xa4u;
      D_801449C0[offset] = 0x64;
      offset = (u32)D_80181B18 * 0xa4u;
      stampGateRecordId[offset] = 8;
      offset = (u32)D_80181B18 * 0xa4u;
      D_801449BF[offset] = 0xc;
      dispatchSceneHandler(0);
      resolveFrontSelection(0x20, 0x650000, 0x80000, 1);
      D_80143F1F = 0xff;
      D_80146875 = 7;
      break;
    }

    case 7:
      if (g_ScenarioProgress != 0x16u) {
        break;
      }

      resolveFrontSelection(0x20, 0x640000, 0x120000, 1);
      D_80143F1F = 0xff;
      setSharedFlagBit(D_8014686C, 0);
      D_80146875 = 8;
      break;

    case 8:
      if (frontModeGateState != 0u) {
        break;
      }

      frontStepCountdownState = 0x1e;
      D_80146875 = 9;
      break;

    case 9: {
      u16* count;
      u16 value;

      count = &frontStepCountdownState;
      value = *count - 1;
      *count = value;
      if (value != 0u) {
        break;
      }

      dispatchSoundCue(0x204);
      D_8014832E = 0x1f;
      setFrontLocalMode(1);
      D_80146875 = 0xa;
      break;
    }

    case 10:
      if (frontModeGateState != 0u) {
        break;
      }

      g_ScenarioProgress = 0x17;
      D_80146875 = 0xb;
      break;

    case 11:
      if (g_ScenarioProgress != 0x1du) {
        break;
      }

      resolveFrontSelection(0x20, 0x640000, 0x140000, 5);
      setSharedFlagBit(D_8014686C, 1);
      D_80146875 = 0xc;
      D_80146258 |= 0x20u;
      break;

    case 12:
      if (frontModeGateState != 0u) {
        break;
      }

      releaseFrontendOverlay();
      g_ScenarioProgress = 0;
      D_80146874 = 0;
      D_80146875 = 0;
      break;
  }
}
