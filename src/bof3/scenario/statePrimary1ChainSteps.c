#include "bof3/bof3.h"

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */
extern u8 sharedFrontFlagState; /* @source 0x80146871 @kind data */
extern u8 D_80144EF8; /* @source 0x80144EF8 @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */
extern u16 frontModeGateState; /* @source 0x80143C40 @kind data */
extern s16 D_801492D8; /* @source 0x801492D8 @kind data */
extern s16 D_801492DA; /* @source 0x801492DA @kind data */
extern u8 frontSelectionState; /* @source 0x80145029 @kind data */
extern u8 D_8014504B; /* @source 0x8014504B @kind data */
extern u16 D_80144F54; /* @source 0x80144F54 @kind data */
extern u8 D_80143F1F; /* @source 0x80143F1F @kind data */
extern u8 pendingEntryModeState; /* @source 0x80143F1E @kind data */
extern u8 frontRequestKindState; /* @source 0x80143F1D @kind data */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind table */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */
extern u8 D_8014504A; /* @source 0x8014504A @kind data */

void setSharedFlagBit(u32 arg0, s32 arg1);
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b, u8 context_kind);
void startFrontendAction(s32 action_id);
void releaseFrontendOverlay(void);
void func_801BE1B0(u32 arg0);
void drawCursorMarker(u16 arg0, u16 arg1, s32 arg2); /* @source 0x801647C4 */
void claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s32 arg3, u8 arg4, u32 arg5);

/* @source 0x801FA9DC
 * @behavior Primary-state handler of this overlay: the dispatcher
 * callProgressHandler5 runs it as entry 1 of the seven-word handler table at
 * 0x801FE678, and it steps the shared secondary sub-state byte D_80146875
 * through this overlay's entry chain, selecting the arm from the 26-slot jump
 * table the payload keeps at 0x801F6C04. Every arm that does work returns
 * untouched while the phase byte D_80143BB0 still reads 2, except the shared
 * reset arms that clear the state tuple. Sub-state 0 clears the progress byte
 * through func_801BE1B0(1) and advances to 1; sub-state 1 waits for progress 1,
 * sets flag bit 1 of the shared bank at D_80144EF8, requests the selector
 * context func_8019FA28(0xBD, 0x10000000, 0x14000000, 2), publishes 2 in
 * D_8014504B, clears D_80144F54, copies frontSelectionState into D_80143F1F and sets
 * bit 0 of sharedFrontFlagState; sub-state 2 starts action 0x12 once the gate halfword
 * frontModeGateState is clear; sub-states 3 and 5 hand action 0x13, the shared
 * position pair D_801492D8/D_801492DA, the step -0x200 or 0x400, 0x20 and 0 to
 * the overlay move helper claimSignedVectorRecord, or hand 0x98 and 0x28 or
 * 0x38 to drawCursorMarker while the phase byte reads 2; sub-states 4 and 6 start
 * action 0x13 and 0x14 unless the record the payload byte D_801FE748 selects in
 * the 0x74-byte-stride table recordTable has bit 0 set; sub-state 7 runs
 * releaseFrontendOverlay, sets flag bit 1 of the shared bank at D_80144EF8 through
 * clearSharedFlagBit, requests selector context 0x82 and clears the state tuple and
 * bit 0 of sharedFrontFlagState; sub-states 20 and 25 share one arm that either runs
 * clearSharedFlagBit with flag 0x77 of exeFlagBank and requests selector context
 * 0x83 or sets flags 2 and 3 of the shared bank at D_80144EF8, requests selector
 * context 0x84 and publishes 0xFF in pendingEntryModeState, and both finish by setting flag
 * 0x8A of exeFlagBank, publishing 0xFF in frontRequestKindState and D_80143F1F, clearing
 * D_80146874 and D_80146875 and clearing bit 0 of sharedFrontFlagState. The body takes no
 * arguments, returns nothing and its 0x20-byte frame keeps $ra at the top and
 * $s0 for the shared bank address across the paired flag calls. The jump table
 * is placed by this target's matching section-placement row for the .rodata
 * section at 0x801F6C04.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary1ChainSteps(void) {
  u8* front;
  u8 flag;
  u8 copied;
  u8* state;
  u8 bits;

  switch (D_80146875) {
  case 0:
    if (D_80143BB0 == 2) {
      return;
    }
    g_ScenarioProgress = 0;
    func_801BE1B0(1);
    D_80146875 = 1;
    return;
  case 1:
    if (g_ScenarioProgress != 1) {
      return;
    }
    setSharedFlagBit((u32)&D_80144EF8, 1);
    func_8019FA28(0xBD, 0x10000000, 0x14000000, 2);
    front = &sharedFrontFlagState;
    copied = frontSelectionState;
    flag = *front;
    D_8014504B = 2;
    D_80144F54 = 0;
    D_80146875 = 2;
    D_80143F1F = copied;
    *front = flag | 1;
    return;
  case 2:
    if (frontModeGateState != 0) {
      return;
    }
    startFrontendAction(0x12);
    D_80143BB0 = 2;
    D_80146875 = 3;
    return;
  case 3:
    if (D_80143BB0 != 2) {
      claimSignedVectorRecord(0x13, D_801492D8, D_801492DA, -0x200, 0x20, 0);
      D_80146875 = 4;
      return;
    }
    drawCursorMarker(0x98, 0x28, 0);
    return;
  case 4:
    if ((recordTable[(u32)D_801FE748 * 0x74u] & 1) != 0) {
      return;
    }
    startFrontendAction(0x13);
    D_80143BB0 = 2;
    D_80146875 = 5;
    return;
  case 5:
    if (D_80143BB0 != 2) {
      claimSignedVectorRecord(0x13, D_801492D8, D_801492DA, 0x400, 0x20, 0);
      D_80146875 = 6;
      return;
    }
    drawCursorMarker(0x98, 0x38, 0);
    return;
  case 6:
    if ((recordTable[(u32)D_801FE748 * 0x74u] & 1) != 0) {
      return;
    }
    startFrontendAction(0x14);
    D_80143BB0 = 2;
    D_80146875 = 7;
    return;
  case 7:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      clearSharedFlagBit((u32)&D_80144EF8, 1);
      func_8019FA28(0xC1, 0x1A8000, 0x1C0000, 0x82);
      state = &sharedFrontFlagState;
      bits = *state;
      D_80146874 = 0;
      D_80146875 = 0;
      *state = bits & 0xFE;
      return;
    }
    drawCursorMarker(0x98, 0x10, 0);
    return;
  case 20:
  case 25:
    if (D_80143BB0 == 2) {
      return;
    }
    if (D_80146875 == 20) {
      clearSharedFlagBit((u32)&exeFlagBank, 0x77);
      D_8014504A = 0;
      func_8019FA28(0xC1, 0x1A8000, 0x1C0000, 0x83);
    } else {
      setSharedFlagBit((u32)&D_80144EF8, 2);
      setSharedFlagBit((u32)&D_80144EF8, 3);
      func_8019FA28(0xC1, 0x1A8000, 0x1C0000, 0x84);
      pendingEntryModeState = 0xFF;
    }
    setSharedFlagBit((u32)&exeFlagBank, 0x8A);
    frontRequestKindState = 0xFF;
    D_80143F1F = 0xFF;
    D_80146874 = 0;
    D_80146875 = 0;
    sharedFrontFlagState &= 0xFE;
  }
}
