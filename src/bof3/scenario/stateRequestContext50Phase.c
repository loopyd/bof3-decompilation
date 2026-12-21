#include "bof3/bof3.h"

/* @source 0x80143C40 @kind data */
extern u16 frontModeGateState;
/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
/* @source 0x80145EC4 @kind data */
extern s32 sharedPositionXState;
/* @source 0x80145EC8 @kind data */
extern s32 sharedPositionYState;
/* @source 0x80146258 @kind data */
extern u16 D_80146258;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x80146867 @kind data */
extern u8 D_80146867;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* @source 0x8014832E @kind data */
extern u8 D_8014832E;
/* Shared main-RAM decision halfword whose bit 1 gates sub-state 0. */
extern u16 D_801490A4;

void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);
void func_801BE1B0(u32 arg0);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void func_801C16B8(void);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
void func_801C1E3C(s32 arg0);
void func_801C601C(u32 arg0);
void func_801C7A54(s32 arg0);

/* @source 0x801FBDBC
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over seventeen values through the overlay-local jump table at
 * 0x801F7394 (payload offset 0x794), each case ending at the shared epilogue.
 * Sub-state 0, once bit 1 of the shared decision halfword D_801490A4 is set,
 * advances to 1 while g_ScenarioProgress reads 1, and otherwise runs the shared
 * overlay release helper releaseFrontendOverlay, clears g_ScenarioProgress, scenarioWindowState,
 * D_80146866, D_80146867, the sub-state byte and the shared primary state byte
 * D_80146874. Sub-state 1 stores 2 into both g_ScenarioProgress and the
 * sub-state byte. Sub-state 2, once g_ScenarioProgress reads 3, clears
 * g_ScenarioProgress, advances to 3, sets bit 0x2D of the shared flag word
 * D_8014686C, requests resolveFrontSelection(0x50, 0x200000, 0xA0000, 0x8E) and stores
 * 0x4F in the shared cue byte D_80143F1F. Sub-state 3, once g_ScenarioProgress
 * reads 7, advances to 4, sets bit 0x2E of the flag word, sets bit 3 of the
 * shared mode halfword D_80146258, sounds cue 0x208 through queueFrontendCue and
 * dispatches D_80145024 & 0x7F: mode 1 requests
 * resolveFrontSelection(0x50, 0x810000, 0x70000, 0x85) and mode 2 requests
 * resolveFrontSelection(0x50, 0x810000, 0x70000, 0x84), each storing 0xFF in
 * D_80143F1F. Sub-state 4, once g_ScenarioProgress reads 2, sets front-end mode
 * 0xD through setFrontLocalMode and advances to 5. Sub-state 5, once the shared gate
 * halfword frontModeGateState reads zero, clears the shared effect-bank byte D_8014832E
 * and advances to 6. Sub-state 6 dispatches D_80145024 & 0x7F: mode 1 calls
 * func_801C1E3C(0) and mode 2 calls func_801C1E3C(1) then func_801C1E3C(3);
 * every mode then stores 1 into D_80146866, advances to 7, requests
 * resolveFrontSelection(0x50, 0xC60000, 0xF8000, 0x82) and stores 0xFF in D_80143F1F.
 * Sub-state 7 arms D_8014832E with 0x1F and advances to 8. Sub-state 8, once
 * g_ScenarioProgress reads 1, calls func_801C601C(0) and advances to 9.
 * Sub-state 9, once g_ScenarioProgress reads 7, sounds cue 0x209, calls
 * activateFrontendSelection(0x66, 0x64, 8) and advances to 0xA. Sub-state 10, once
 * g_ScenarioProgress reads 0xB, calls func_801BFE34(sharedPositionXState, sharedPositionYState,
 * 0x16) and func_801C7A54(0x16) and advances to 0xB. Sub-state 11, once
 * g_ScenarioProgress reads 0xC, calls func_801BE1B0(3) and
 * activateFrontendSelection(0x6A, 0x64, 0x10) and advances to 0xC. Sub-state 12, once
 * g_ScenarioProgress reads 0x14, advances to 0xD, sets bit 0x2F of the flag
 * word and sets front-end mode 0xD through setFrontLocalMode. Sub-state 13, once
 * frontModeGateState reads zero, clears D_8014832E and advances to 0xE. Sub-state 14
 * dispatches D_80145024 & 0x7F: both modes advance to 0xF and call
 * dispatchSceneHandler(1); mode 1 then calls dispatchSceneHandler(2) and requests
 * resolveFrontSelection(0x50, 0x810000, 0xB0000, 0x81) while mode 2 calls
 * dispatchSceneHandler(3) and requests resolveFrontSelection(0x50, 0x810000, 0xB0000, 0x80).
 * Sub-state 15 arms D_8014832E with 0x1F and advances to 0x10. Sub-state 0x10,
 * once g_ScenarioProgress reads 8, runs func_801C16B8, toggles bit 3 of the
 * shared mode halfword, sets bit 0x3D of the flag word, runs the release helper
 * and clears scenarioWindowState, D_80146866, D_80146867, the sub-state byte and
 * D_80146874. It takes no arguments and returns nothing; the 0x18-byte frame
 * keeps $ra and $s0 (the g_ScenarioProgress pointer of sub-state 0) across the
 * calls, the clear tail after the release helper is shared by sub-states 0 and
 * 0x10, the effect-bank clear tail by sub-states 5 and 13, and the context
 * request and cue-byte tail by sub-state 3 and sub-state 6. Its 1332 bytes were
 * written from the `switch (D_80146875)` jump-table spelling of the exact
 * siblings stateRequestContext2D (0x801F8EB0) and audioStartAction23Phase
 * (0x801F96E0) together with the mode-dispatch, context-request and release-tail
 * statement shapes of stateModeContext4E (0x801FC380) and stateFrontMode0D
 * (0x801F8CAC), with this span's own case set, progress constants, flag bits,
 * cue ids, context bundles and helper arguments read from its bytes. The name
 * records the evidenced selector context 0x50 bundle that sub-states 3, 6 and 14
 * request.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRequestContext50Phase(void) {
  switch (D_80146875) {
  case 0: {
    u8* progress;
    if ((D_801490A4 & 2) != 0) {
      progress = &g_ScenarioProgress;
      if (*progress == 1) {
        D_80146875 = 1;
      } else {
        releaseFrontendOverlay();
        *progress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146867 = 0;
        D_80146875 = 0;
        D_80146874 = 0;
      }
    }
    break;
  }
  case 1:
    g_ScenarioProgress = 2;
    D_80146875 = 2;
    break;
  case 2: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 3) {
      *progress = 0;
      D_80146875 = 3;
      setSharedFlagBit(D_8014686C, 0x2D);
      resolveFrontSelection(0x50, 0x200000, 0xA0000, 0x8E);
      D_80143F1F = 0x4F;
    }
    break;
  }
  case 3:
    if (g_ScenarioProgress == 7) {
      D_80146875 = 4;
      setSharedFlagBit(D_8014686C, 0x2E);
      D_80146258 |= 8;
      queueFrontendCue(0x208);
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x50, 0x810000, 0x70000, 0x85);
        D_80143F1F = 0xFF;
        break;
      case 2:
        resolveFrontSelection(0x50, 0x810000, 0x70000, 0x84);
        D_80143F1F = 0xFF;
        break;
      }
    }
    break;
  case 4:
    if (g_ScenarioProgress == 2) {
      setFrontLocalMode(0xD);
      D_80146875 = 5;
    }
    break;
  case 5:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      D_80146875 = 6;
    }
    break;
  case 6:
    switch (D_80145024 & 0x7F) {
    case 1:
      func_801C1E3C(0);
      break;
    case 2:
      func_801C1E3C(1);
      func_801C1E3C(3);
      break;
    }
    D_80146866 = 1;
    D_80146875 = 7;
    resolveFrontSelection(0x50, 0xC60000, 0xF8000, 0x82);
    D_80143F1F = 0xFF;
    break;
  case 7:
    D_8014832E = 0x1F;
    D_80146875 = 8;
    break;
  case 8:
    if (g_ScenarioProgress == 1) {
      func_801C601C(0);
      D_80146875 = 9;
    }
    break;
  case 9:
    if (g_ScenarioProgress == 7) {
      queueFrontendCue(0x209);
      activateFrontendSelection(0x66, 0x64, 8);
      D_80146875 = 0xA;
    }
    break;
  case 10:
    if (g_ScenarioProgress == 0xB) {
      func_801BFE34(sharedPositionXState, sharedPositionYState, 0x16);
      func_801C7A54(0x16);
      D_80146875 = 0xB;
    }
    break;
  case 11:
    if (g_ScenarioProgress == 0xC) {
      func_801BE1B0(3);
      activateFrontendSelection(0x6A, 0x64, 0x10);
      D_80146875 = 0xC;
    }
    break;
  case 12:
    if (g_ScenarioProgress == 0x14) {
      D_80146875 = 0xD;
      setSharedFlagBit(D_8014686C, 0x2F);
      setFrontLocalMode(0xD);
    }
    break;
  case 13:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      D_80146875 = 0xE;
    }
    break;
  case 14:
    switch (D_80145024 & 0x7F) {
    case 1:
      D_80146875 = 0xF;
      dispatchSceneHandler(1);
      dispatchSceneHandler(2);
      resolveFrontSelection(0x50, 0x810000, 0xB0000, 0x81);
      break;
    case 2:
      D_80146875 = 0xF;
      dispatchSceneHandler(1);
      dispatchSceneHandler(3);
      resolveFrontSelection(0x50, 0x810000, 0xB0000, 0x80);
      break;
    }
    break;
  case 15:
    D_8014832E = 0x1F;
    D_80146875 = 0x10;
    break;
  case 16:
    if (g_ScenarioProgress == 8) {
      func_801C16B8();
      D_80146258 ^= 8;
      setSharedFlagBit(D_8014686C, 0x3D);
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
