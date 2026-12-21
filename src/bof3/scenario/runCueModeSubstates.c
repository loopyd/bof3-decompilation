#include "bof3/bof3.h"

extern u16 frontModeGateState; /* @source 0x80143C40 */
extern u16 D_801490A4;
extern u8 D_80144F5A;
extern u8 D_80146254;
extern u16 D_80146258;
extern u8 g_ScenarioProgress;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;

/* Shared front-end mode request of the main executable. */
void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end startup helper of the main executable. */
void startFrontendSession(void);
/* Shared scripted motion helper of the main executable. */
void func_8015D554(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
/* Shared front-end cue queue of the main executable. */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared frame timer re-arm of the main executable. */
void func_801636A0(u32 arg0, u32 arg1);
/* Shared front-end predicate of the main executable. */
u32 func_80163EA0(void);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared field-record reinitializer of the etc/game overlay. */
void func_801C16B8(void);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801F9EA4
 * @behavior Primary state 0x0F handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * thirteen-word absolute case table at 0x801F6E74, bounded by sltiu against
 * 0xD, so sub-states 0 through 0xC select a case and larger values return
 * through the single epilogue; slots 6 through 9 are empty. Sub-state 0 reads
 * and clears the shared progress byte g_ScenarioProgress: on progress 5 it
 * clears progress, stores 2 in D_80146866, calls setFrontLocalMode(0xD) and
 * advances to 1; on progress 6 it clears progress, scenarioWindowState, D_80146866,
 * releases the overlay and clears D_80146875 and D_80146874. Sub-state 1, on a
 * clear frontModeGateState gate, clears D_8014832E, runs func_801C16B8, advances to 2
 * and calls func_8015D554(0, 0, 4, 0x1E). Sub-state 2 runs func_801636A0(0, 1)
 * and advances to 3; sub-state 3 advances to 4 when the low byte of
 * func_80163EA0 is non-zero. Sub-state 4 advances to 5 and seeds
 * resolveFrontSelection(0x1B, 0x5E0000, 0x490000, kind) with kind 0x8E when
 * D_80146254 reads 3, 0x8C when D_80144F5A is zero and 0x8D otherwise, then
 * queues activateFrontendSelection(0x21, 0x64, 8). Sub-state 5, on progress 1, clears
 * D_80146866, releases and clears D_80146875 and D_80146874. Sub-state 0xA runs
 * startFrontendSession, raises mode bit 8 of D_80146258, sets flag 0x18 of D_8014686C,
 * runs func_801BE1B0(0x11) and advances to 0xB. Sub-state 0xB, on progress 1,
 * stores 4 in D_80146866, advances to 0xC and seeds resolveFrontSelection(0x1B,
 * 0x5C0000, 0x480000, 0x93). Sub-state 0xC runs func_8015D554 and
 * func_801C16B8, clears D_80146875 and toggles mode bit 8 when progress is 5
 * and bit 2 of D_801490A4 is set, and when progress is 6 clears scenarioWindowState and
 * D_80146866, releases the overlay, clears D_80146875 and D_80146874 and
 * toggles mode bit 8. It takes no arguments and returns nothing; its 0x18-byte
 * frame keeps $ra and $s0. The span is a complete function with its own
 * prologue and one jr $ra, holds no byte-identical copy in the payload set, and
 * was written directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runCueModeSubstates(void) {
  switch (D_80146875) {
  case 0: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress == 5) {
      *progress = 0;
      D_80146866 = 2;
      setFrontLocalMode(0xD);
      D_80146875 = 1;
    }
    if (*progress == 6) {
      *progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 1:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      func_801C16B8();
      D_80146875 = 2;
      func_8015D554(0, 0, 4, 0x1E);
    }
    break;
  case 2:
    func_801636A0(0, 1);
    D_80146875 = 3;
    break;
  case 3:
    if ((u8)func_80163EA0() != 0) {
      D_80146875 = 4;
    }
    break;
  case 4:
    if (D_80146254 == 3) {
      D_80146875 = 5;
      resolveFrontSelection(0x1B, 0x5E0000, 0x490000, 0x8E);
    } else if (D_80144F5A == 0) {
      D_80146875 = 5;
      resolveFrontSelection(0x1B, 0x5E0000, 0x490000, 0x8C);
    } else {
      D_80146875 = 5;
      resolveFrontSelection(0x1B, 0x5E0000, 0x490000, 0x8D);
    }
    activateFrontendSelection(0x21, 0x64, 8);
    break;
  case 5:
    if (g_ScenarioProgress == 1) {
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 6:
  case 7:
  case 8:
  case 9:
    break;
  case 0xA:
    startFrontendSession();
    D_80146258 |= 8;
    setSharedFlagBit(D_8014686C, 0x18);
    func_801BE1B0(0x11);
    D_80146875 = 0xB;
    break;
  case 0xB:
    if (g_ScenarioProgress == 1) {
      D_80146866 = 4;
      D_80146875 = 0xC;
      resolveFrontSelection(0x1B, 0x5C0000, 0x480000, 0x93);
    }
    break;
  case 0xC:
    if (g_ScenarioProgress == 5) {
      if ((D_801490A4 & 2) != 0) {
        func_8015D554(0, 0, 4, 0x1E);
        func_801C16B8();
        D_80146875 = 0;
        D_80146258 ^= 8;
      }
    }
    if (g_ScenarioProgress == 6) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      D_80146258 ^= 8;
    }
    break;
  }
}
