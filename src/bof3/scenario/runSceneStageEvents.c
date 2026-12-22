#include "bof3/bof3.h"

extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
extern u8 frontSelectionState;
extern u16 D_80146258;
extern u32 D_8014686C;
extern u8 sharedFrontFlagState; /* @source 0x80146871 */
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;
extern u8 g_ScenarioProgress;

void func_801C16B8(void);
void func_80161D20(u8 arg0);
void func_801636A0(s32 arg0, s32 arg1);
s32 func_80163EA0(void);
void func_80161D74(u8 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void releaseFrontendOverlay(void);

/* @source 0x801FB6DC
 * @behavior Overlay primary-state handler: it switches the shared sub-state
 * byte D_80146875 over seven cases. State 0 advances to 1 when
 * g_ScenarioProgress reads 3; state 1 advances to 2 at progress 0x0D; state 2 at
 * progress 0x10 calls setFrontLocalMode(0) and advances to 3; state 3, while the
 * shared halfword frontModeGateState reads zero, increments g_ScenarioProgress, calls
 * func_801C16B8, queues func_80161D20(frontSelectionState), calls func_801636A0(0, 1),
 * clears D_8014832E and advances to 4; state 4, when func_80163EA0 returns a
 * non-zero low byte, calls func_80161D74(frontSelectionState), clears bit 0 of
 * sharedFrontFlagState, clears scenario flag mode 2 through setSharedFlagBit(D_8014686C, 2),
 * queues resolveFrontSelection(0xAF, 0x2D8000, 0x5E0000, 0x83), sets frontRequestKindState and
 * pendingEntryModeState to 0xFF and advances to 5; state 5, while frontModeGateState reads zero,
 * sets D_8014832E to 0x1F, calls setFrontLocalMode(1) and advances to 6; and state
 * 6, while frontModeGateState reads zero, increments g_ScenarioProgress, calls
 * releaseFrontendOverlay, clears bit 0x08 of D_80146258 and clears D_80146874 and
 * D_80146875. Every other value returns untouched; its 0x18-byte frame keeps
 * only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSceneStageEvents(void) {
  u8* progress;
  u8* flags;

  switch (D_80146875) {
    case 0:
      if (g_ScenarioProgress == 3) {
        D_80146875 = 1;
      }
      break;

    case 1:
      if (g_ScenarioProgress == 0xD) {
        D_80146875 = 2;
      }
      break;

    case 2:
      if (g_ScenarioProgress == 0x10) {
        setFrontLocalMode(0);
        D_80146875 = 3;
      }
      break;

    case 3:
      if (frontModeGateState == 0) {
        u8* value = &g_ScenarioProgress;
        (*value)++;
        func_801C16B8();
        func_80161D20(frontSelectionState);
        func_801636A0(0, 1);
        D_8014832E = 0;
        D_80146875 = 4;
      }
      break;

    case 4:
      if ((func_80163EA0() & 0xFF) != 0) {
        func_80161D74(frontSelectionState);
        flags = &sharedFrontFlagState;
        *flags &= 0xFE;
        setSharedFlagBit(D_8014686C, 2);
        resolveFrontSelection(0xAF, 0x2D8000, 0x5E0000, 0x83);
        frontRequestKindState = 0xFF;
        pendingEntryModeState = 0xFF;
        D_80146875 = 5;
      }
      break;

    case 5:
      if (frontModeGateState == 0) {
        D_8014832E = 0x1F;
        setFrontLocalMode(1);
        D_80146875 = 6;
      }
      break;

    case 6:
      if (frontModeGateState == 0) {
        u8* value = &g_ScenarioProgress;
        (*value)++;
        releaseFrontendOverlay();
        D_80146258 &= 0xFFF7;
        D_80146874 = 0;
        D_80146875 = 0;
      }
      break;
  }
}
