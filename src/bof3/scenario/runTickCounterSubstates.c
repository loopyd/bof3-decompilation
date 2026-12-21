#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u8 D_80143BB0;
extern u8 D_80143F1F;
extern u16 D_80146258;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u8 sharedFrontFlagState; /* @source 0x80146871 */
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;
extern u16 D_8014932A;
extern u8 D_80149333;

/* Shared tick counter helper of this overlay. */
void alternateTickCounterPhases(u8 step);
/* Shared front-end mode request of the main executable. */
void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
/* Shared front-end action dispatcher of the main executable. */
void startFrontendAction(u32 arg0);
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end action helper of the main executable. */
void func_8015D404(u32 arg0, s32 arg1);
/* Shared front-end cue helper of the main executable. */
void queueFrontendCue(u32 arg0); /* @source 0x8015DF18 */
/* Shared front-end cue queue of the main executable. */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared frame timer re-arm of the main executable. */
void func_801636A0(u32 arg0, u32 arg1);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
/* Shared field-record reinitializer of the etc/game overlay. */
void func_801C16B8(void);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C601C(u32 arg0);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C7A54(s32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801FA548
 * @behavior Primary state 0x11 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * thirty-word absolute case table at 0x801F6F0C, bounded by sltiu against
 * 0x1E, so sub-states 0 through 0x1D select a case and larger values return
 * through the single epilogue. Sub-state 0 runs func_8015D404(0, 0),
 * activateFrontendSelection(0x25, 0x64, 8), startFrontendAction(0x14), arms D_80143BB0 with 2
 * and advances to 1. Sub-state 1, while D_80143BB0 differs from 2, runs
 * func_801C601C(2) and advances to 2. Sub-state 2, on progress 1, runs
 * func_801BE1B0(5) and advances to 3. Sub-state 3, on progress 6, runs
 * func_8015D404(0, 1), advances to 4 and raises mode bit 8. Sub-state 4, on
 * progress 0xE, runs func_801636A0(1, 1), queues queueFrontendCue(0x203), clears
 * scenarioWindowState and D_80146867 and advances to 5. Sub-state 5 runs
 * alternateTickCounterPhases(0xA) and, on progress 0x14, sets D_80149333 to 2,
 * clears the halfword D_8014932A, scenarioWindowState and D_80146867, sets progress
 * 0x15 and D_80146875 to 0xF, and queues queueFrontendCue(0x204). Sub-states 6
 * through 14 are empty. Sub-state 15, on progress 0x19, queues
 * queueFrontendCue(0x201), requests mode 0xF and advances to 0x10. Sub-state 16,
 * on a clear frontModeGateState gate, sets progress 0x1A, clears D_8014832E and
 * advances to 0x11. Sub-state 17, on progress 0x1B, arms D_8014832E with 0x1F,
 * requests mode 0x10, advances to 0x12, runs func_801BFE34(0x1C0000, 0x5B0000,
 * 0xC) and stores 0x1C in progress. Sub-state 18, on progress 0x1D, runs
 * func_801C7A54(0xC) and advances to 0x13. Sub-state 19, on progress 0x23, runs
 * func_8015D404(0, 0), func_8015D404(0, 1) and func_801BE1B0(6), then advances to
 * 0x14. Sub-state 20, on progress 0x2B, requests mode 0xD and advances to 0x15.
 * Sub-states 21 and 26 clear D_8014832E and advance to 0x16 and 0x1B on a
 * clear frontModeGateState gate. Sub-state 22 runs startFrontendAction(0x29), arms
 * D_80143BB0 with 2 and advances to 0x17. Sub-state 23, while D_80143BB0
 * differs from 2, advances to 0x18, sets flag 0x36, seeds
 * resolveFrontSelection(0, 0x200000, 0x160000, 0x84) and writes 1 to
 * D_80143F1F. Sub-state 24 runs func_801C601C(1) and advances to 0x19.
 * Sub-state 25, on progress 1, requests mode 0xD and advances to 0x1A.
 * Sub-state 27 runs startFrontendAction(0x38), arms D_80143BB0 with 2 and advances to
 * 0x1C. Sub-state 28, while D_80143BB0 differs from 2, stores 6 in D_80146866,
 * advances to 0x1D, toggles bit 1 of sharedFrontFlagState and seeds
 * resolveFrontSelection(5, 0x530000, 0x230000, 0x87). Sub-state 29, on progress
 * 6, runs func_801C16B8, clears scenarioWindowState, D_80146866 and D_80146867, toggles
 * mode bit 8, releases the overlay and clears D_80146875 and D_80146874. It
 * takes no arguments and returns nothing; its 0x18-byte frame keeps $ra and
 * $s0. The span is a complete function with its own prologue and one jr $ra,
 * holds no byte-identical copy in the payload set, and was written directly
 * from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runTickCounterSubstates(void) {
  switch (D_80146875) {
  case 0:
    func_8015D404(0, 0);
    activateFrontendSelection(0x25, 0x64, 8);
    startFrontendAction(0x14);
    D_80143BB0 = 2;
    D_80146875 = 1;
    break;
  case 1:
    if (D_80143BB0 != 2) {
      func_801C601C(2);
      D_80146875 = 2;
    }
    break;
  case 2:
    if (g_ScenarioProgress == 1) {
      func_801BE1B0(5);
      D_80146875 = 3;
    }
    break;
  case 3:
    if (g_ScenarioProgress == 6) {
      func_8015D404(0, 1);
      D_80146875 = 4;
      D_80146258 |= 8;
    }
    break;
  case 4:
    if (g_ScenarioProgress == 0xE) {
      func_801636A0(1, 1);
      queueFrontendCue(0x203);
      scenarioWindowState = 0;
      D_80146867 = 0;
      D_80146875 = 5;
    }
    break;
  case 5: {
    u8 *progress;

    alternateTickCounterPhases(0xA);
    progress = &g_ScenarioProgress;
    if (*progress == 0x14) {
      D_80149333 = 2;
      D_8014932A = 0;
      scenarioWindowState = 0;
      D_80146867 = 0;
      *progress = 0x15;
      D_80146875 = 0xF;
      queueFrontendCue(0x204);
    }
    break;
  }
  case 6:
  case 7:
  case 8:
  case 9:
  case 10:
  case 11:
  case 12:
  case 13:
  case 14:
    break;
  case 15:
    if (g_ScenarioProgress == 0x19) {
      queueFrontendCue(0x201);
      setFrontLocalMode(0xF);
      D_80146875 = 0x10;
    }
    break;
  case 16:
    if (frontModeGateState == 0) {
      g_ScenarioProgress = 0x1A;
      D_8014832E = 0;
      D_80146875 = 0x11;
    }
    break;
  case 17: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress == 0x1B) {
      D_8014832E = 0x1F;
      setFrontLocalMode(0x10);
      D_80146875 = 0x12;
      func_801BFE34(0x1C0000, 0x5B0000, 0xC);
      *progress = 0x1C;
    }
    break;
  }
  case 18:
    if (g_ScenarioProgress == 0x1D) {
      func_801C7A54(0xC);
      D_80146875 = 0x13;
    }
    break;
  case 19:
    if (g_ScenarioProgress == 0x23) {
      func_8015D404(0, 0);
      func_8015D404(0, 1);
      func_801BE1B0(6);
      D_80146875 = 0x14;
    }
    break;
  case 20:
    if (g_ScenarioProgress == 0x2B) {
      setFrontLocalMode(0xD);
      D_80146875 = 0x15;
    }
    break;
  case 21:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      D_80146875 = 0x16;
    }
    break;
  case 22:
    startFrontendAction(0x29);
    D_80143BB0 = 2;
    D_80146875 = 0x17;
    break;
  case 23:
    if (D_80143BB0 != 2) {
      D_80146875 = 0x18;
      setSharedFlagBit(D_8014686C, 0x36);
      resolveFrontSelection(0, 0x200000, 0x160000, 0x84);
      D_80143F1F = 1;
    }
    break;
  case 24:
    func_801C601C(1);
    D_80146875 = 0x19;
    break;
  case 25:
    if (g_ScenarioProgress == 1) {
      setFrontLocalMode(0xD);
      D_80146875 = 0x1A;
    }
    break;
  case 26:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      D_80146875 = 0x1B;
    }
    break;
  case 27:
    startFrontendAction(0x38);
    D_80143BB0 = 2;
    D_80146875 = 0x1C;
    break;
  case 28:
    if (D_80143BB0 != 2) {
      D_80146866 = 6;
      D_80146875 = 0x1D;
      sharedFrontFlagState ^= 1;
      resolveFrontSelection(5, 0x530000, 0x230000, 0x87);
    }
    break;
  case 29:
    if (g_ScenarioProgress == 6) {
      func_801C16B8();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146258 ^= 8;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
