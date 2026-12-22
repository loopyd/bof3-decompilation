#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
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
/* @source 0x80146876 @kind data */
extern u16 frontStepCountdownState;
/* @source 0x80148FD8 @kind data */
extern u8 D_80148FD8;
/* @source 0x80149008 @kind data */
extern s8 D_80149008;
/* Shared main-RAM decision halfword whose bit 1 gates sub-state 0. */
extern u16 D_801490A4;

void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_8015D104(u32 arg0, u32 arg1);
void func_8015D228(u32 arg0);
void func_8015D404(u32 arg0, s32 arg1);
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);
void func_801BE1B0(u32 arg0);
void func_801C7A54(s32 arg0);
void func_801C601C(u32 arg0);

/* @source 0x801FB66C
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over thirty-one values through the overlay-local jump table
 * at 0x801F7314 (payload offset 0x714), where values 3, 4, 13, 14, 17-20 and 23
 * fall to the shared epilogue untouched. Sub-state 0, once bit 1 of the shared
 * decision halfword D_801490A4 is set, clears g_ScenarioProgress through a
 * local pointer and runs startFrontendAction with 0x22 and advances to 1 while the
 * progress byte read 1, or with 0x20 and advances to 2 otherwise, latching
 * D_80143BB0 to 2 in both arms. Sub-state 1, once D_80143BB0 reads anything
 * other than 2, starts audio action 0x20, latches D_80143BB0 to 2 and advances
 * to 2. Sub-state 2, once D_80143BB0 differs from 2, advances to 6 when
 * g_ScenarioProgress reads 3 and to 5 otherwise. Sub-state 5 runs the shared
 * overlay release helper releaseFrontendOverlay, clears g_ScenarioProgress, scenarioWindowState,
 * D_80146866, D_80146867, D_80146875 and D_80146874. Sub-state 6 stores 5 into
 * g_ScenarioProgress and advances to 7. Sub-state 7, once g_ScenarioProgress
 * reads 6, clears it through a local pointer, advances to 8, sets bit 0x28 of
 * the shared flag word D_8014686C and dispatches D_80145024 & 0x7F: mode 1
 * requests resolveFrontSelection(0x51, 0x350000, 0x70000, 0x81) and mode 2 requests
 * resolveFrontSelection(0x51, 0x350000, 0x70000, 0x80). Sub-state 8 calls
 * func_8015D404(0, 0), sounds cue 0x208, stores 0x7F into D_80149008, clears
 * D_80148FD8 and advances to 9. Sub-state 9, once g_ScenarioProgress reads 1,
 * advances to 0xA. Sub-state 10, once g_ScenarioProgress reads 5, advances to
 * 0xB and clears the shared halfword frontStepCountdownState. Sub-state 11 increments
 * frontStepCountdownState through a local pointer and, once the new value reaches 0xC8,
 * sounds cue 0x209, clears the counter and advances to 0xC; it then calls
 * func_8015D104(0x10, 4) and func_8015D228(0x10) and, while the signed byte
 * D_80149008 is below 9, sounds cue 0x209, clears the counter and advances to
 * 0xC. Sub-state 12, once g_ScenarioProgress reads 6, runs
 * activateFrontendSelection(0x4E, 0x64, 8) and advances to 0xF. Sub-state 15, once
 * g_ScenarioProgress reads 0xF, advances to 0x10, sets bit 0x29 of the flag
 * word and dispatches D_80145024 & 0x7F to
 * resolveFrontSelection(0x51, 0x350000, 0x70000, 0x83) or kind 0x82, storing 0xFF in
 * the shared cue byte D_80143F1F. Sub-state 16 sounds cue 0x208 and advances to
 * 0x15. Sub-state 0x15, once g_ScenarioProgress reads 0x11, advances to 0x16,
 * sets bit 0x2A of the flag word and requests
 * resolveFrontSelection(0x51, 0x5A0000, 0x60000, 0x84), storing 0xFF in D_80143F1F.
 * Sub-state 0x16, once g_ScenarioProgress reads 0x10, advances to 0x18, stores 2
 * into D_80146866 and dispatches D_80145024 & 0x7F to
 * resolveFrontSelection(0x51, 0xC50000, 0xE0000, 0x86) or kind 0x85, storing 0xFF in
 * D_80143F1F. Sub-state 0x18, once g_ScenarioProgress reads 6, sounds cue 0x209,
 * calls func_801C7A54(0x15) and advances to 0x19. Sub-state 0x19, once
 * g_ScenarioProgress reads 0xA, sets bit 0x3C of the flag word, advances to
 * 0x1A and dispatches D_80145024 & 0x7F to func_801BE1B0(8) or func_801BE1B0(7).
 * Sub-state 0x1A, once g_ScenarioProgress reads 0xE, advances to 0x1B and
 * dispatches D_80145024 & 0x7F to
 * resolveFrontSelection(0x51, 0x340000, 0x90000, 0x8A) or kind 0x89, storing 0x4E in
 * D_80143F1F. Sub-state 0x1B, once g_ScenarioProgress reads 0x15, requests
 * resolveFrontSelection(0x4E, 0x280000, 0xAD0000, 0x88), advances to 0x1C and stores
 * 0x4F in D_80143F1F. Sub-state 0x1C, once g_ScenarioProgress reads 1, calls
 * func_801C601C(0), advances to 0x1D and sets bit 0x2C of the flag word.
 * Sub-state 0x1D, once g_ScenarioProgress reads 0xA, advances to 0x1E, sets bit
 * 0x2B of the flag word and dispatches D_80145024 & 0x7F to
 * resolveFrontSelection(0x51, 0x340000, 0x70000, 0x8C) or kind 0x8B. Sub-state 0x1E,
 * once g_ScenarioProgress reads 1, runs the release helper and clears
 * scenarioWindowState, D_80146866, D_80146867, D_80146875 and D_80146874. It takes no
 * arguments and returns nothing; the 0x18-byte frame keeps $ra and $s0 (the
 * counter pointer of sub-state 11) across the calls, the release tail is shared
 * by sub-states 5 and 0x1E, the context request and cue-byte tail by sub-states
 * 0x15, 0x16 and 0x1A, and the context request tail by the mode arms of
 * sub-states 15 and 0x19. Its 1872 bytes were written from the
 * `switch (D_80146875)` jump-table spelling of the exact siblings
 * stateRequestContext50Phase (0x801FBDBC) and audioStartAction23Phase
 * (0x801F96E0) together with the mode-dispatch, job-pointer, counter and
 * shared-tail statement shapes of stateRequestContext2D (0x801F8EB0) and
 * audioStartAction0D (0x801F87C4), with this span's own case set, action ids,
 * progress constants, flag bits, cue ids, context bundles and helper arguments
 * read from its bytes. The name records the evidenced selector context 0x51
 * bundle that six of its sub-states request.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRequestContext51Phase(void) {
  switch (D_80146875) {
  case 0: {
    u8* progress;
    if ((D_801490A4 & 2) != 0) {
      progress = &g_ScenarioProgress;
      if (*progress == 1) {
        *progress = 0;
        startFrontendAction(0x22);
        D_80143BB0 = 2;
        D_80146875 = 1;
      } else {
        *progress = 0;
        startFrontendAction(0x20);
        D_80143BB0 = 2;
        D_80146875 = 2;
      }
    }
    break;
  }
  case 1: {
    u8* phase = &D_80143BB0;
    if (*phase != 2) {
      startFrontendAction(0x20);
      *phase = 2;
      D_80146875 = 2;
    }
    break;
  }
  case 2:
    if (D_80143BB0 != 2) {
      if (g_ScenarioProgress == 3) {
        D_80146875 = 6;
      } else {
        D_80146875 = 5;
      }
    }
    break;
  case 5:
    releaseFrontendOverlay();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 6:
    g_ScenarioProgress = 5;
    D_80146875 = 7;
    break;
  case 7: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 6) {
      *progress = 0;
      D_80146875 = 8;
      setSharedFlagBit(D_8014686C, 0x28);
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x51, 0x350000, 0x70000, 0x81);
        break;
      case 2:
        resolveFrontSelection(0x51, 0x350000, 0x70000, 0x80);
        break;
      }
    }
    break;
  }
  case 8:
    func_8015D404(0, 0);
    queueFrontendCue(0x208);
    D_80149008 = 0x7F;
    D_80148FD8 = 0;
    D_80146875 = 9;
    break;
  case 9:
    if (g_ScenarioProgress == 1) {
      D_80146875 = 0xA;
    }
    break;
  case 10:
    if (g_ScenarioProgress == 5) {
      D_80146875 = 0xB;
      frontStepCountdownState = 0;
    }
    break;
  case 11: {
    u16* count = &frontStepCountdownState;
    u16 next;
    next = *count + 1;
    *count = next;
    if (next >= 0xC8) {
      queueFrontendCue(0x209);
      *count = 0;
      D_80146875 = 0xC;
    }
    func_8015D104(0x10, 4);
    func_8015D228(0x10);
    if (D_80149008 < 9) {
      queueFrontendCue(0x209);
      *count = 0;
      D_80146875 = 0xC;
    }
    break;
  }
  case 12:
    if (g_ScenarioProgress == 6) {
      activateFrontendSelection(0x4E, 0x64, 8);
      D_80146875 = 0xF;
    }
    break;
  case 15:
    if (g_ScenarioProgress == 0xF) {
      D_80146875 = 0x10;
      setSharedFlagBit(D_8014686C, 0x29);
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x51, 0x350000, 0x70000, 0x83);
        D_80143F1F = 0xFF;
        break;
      case 2:
        resolveFrontSelection(0x51, 0x350000, 0x70000, 0x82);
        D_80143F1F = 0xFF;
        break;
      }
    }
    break;
  case 16:
    queueFrontendCue(0x208);
    D_80146875 = 0x15;
    break;
  case 21:
    if (g_ScenarioProgress == 0x11) {
      D_80146875 = 0x16;
      setSharedFlagBit(D_8014686C, 0x2A);
      resolveFrontSelection(0x51, 0x5A0000, 0x60000, 0x84);
      D_80143F1F = 0xFF;
    }
    break;
  case 22:
    if (g_ScenarioProgress == 0x10) {
      D_80146875 = 0x18;
      D_80146866 = 2;
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x51, 0xC50000, 0xE0000, 0x86);
        D_80143F1F = 0xFF;
        break;
      case 2:
        resolveFrontSelection(0x51, 0xC50000, 0xE0000, 0x85);
        D_80143F1F = 0xFF;
        break;
      }
    }
    break;
  case 24:
    if (g_ScenarioProgress == 6) {
      queueFrontendCue(0x209);
      func_801C7A54(0x15);
      D_80146875 = 0x19;
    }
    break;
  case 25:
    if (g_ScenarioProgress == 0xA) {
      setSharedFlagBit(D_8014686C, 0x3C);
      D_80146875 = 0x1A;
      switch (D_80145024 & 0x7F) {
      case 1:
        func_801BE1B0(8);
        break;
      case 2:
        func_801BE1B0(7);
        break;
      }
    }
    break;
  case 26:
    if (g_ScenarioProgress == 0xE) {
      D_80146875 = 0x1B;
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x51, 0x340000, 0x90000, 0x8A);
        D_80143F1F = 0x4E;
        break;
      case 2:
        resolveFrontSelection(0x51, 0x340000, 0x90000, 0x89);
        D_80143F1F = 0x4E;
        break;
      }
    }
    break;
  case 27:
    if (g_ScenarioProgress == 0x15) {
      D_80146875 = 0x1C;
      resolveFrontSelection(0x4E, 0x280000, 0xAD0000, 0x88);
      D_80143F1F = 0x4F;
    }
    break;
  case 28:
    if (g_ScenarioProgress == 1) {
      func_801C601C(0);
      D_80146875 = 0x1D;
      setSharedFlagBit(D_8014686C, 0x2C);
    }
    break;
  case 29:
    if (g_ScenarioProgress == 0xA) {
      D_80146875 = 0x1E;
      setSharedFlagBit(D_8014686C, 0x2B);
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x51, 0x340000, 0x70000, 0x8C);
        break;
      case 2:
        resolveFrontSelection(0x51, 0x340000, 0x70000, 0x8B);
        break;
      }
    }
    break;
  case 30:
    if (g_ScenarioProgress == 1) {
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
