#include "bof3/bof3.h"

extern u16 D_80146258;
extern u8 D_80146254;
extern u8 g_ScenarioProgress;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;
extern u8 D_80143BB0;
extern u16 frontModeGateState; /* @source 0x80143C40 */

/* Shared front-end mode request of the main executable. */
void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
/* Shared front-end action dispatcher of the main executable. */
void startFrontendAction(u32 arg0);
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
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

/* @source 0x801F7C38
 * @behavior Primary state 2 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * thirty-six-word absolute case table at 0x801F6C3C, bounded by sltiu against
 * 0x24, so sub-states 0 through 0x23 select a case and larger values return
 * through the single epilogue; most slots are empty. Sub-state 0 advances to 1
 * and seeds resolveFrontSelection(0xF, 0x360000, 0x500000, 0x80). Sub-state 1
 * arms the effect bank D_8014832E with 0x1F and advances to 2. Sub-state 2, on
 * progress 8, raises mode flags 6 in D_80146258, releases the overlay, clears
 * scenarioWindowState, D_80146866, D_80146875 and D_80146874 and sets flag 4 of
 * D_8014686C. Sub-state 5 runs func_801BE1B0(1) and advances to 6; sub-state 6,
 * on progress 0x22, releases, clears scenarioWindowState, D_80146866, D_80146875 and
 * D_80146874, sets flags 5 and 6 of D_8014686C, toggles mode bits 0xB0 of
 * D_80146258 and seeds resolveFrontSelection(0x1A, 0x310000, 0x4B0000, 0x85).
 * Sub-state 7 runs func_801BE1B0(2) and advances to 8; sub-state 8 repeats the
 * release, clearing scenarioWindowState, D_80146866, D_80146874 and D_80146875 in that
 * order before the same flag and selector steps. Sub-state 20, on progress
 * 0x1E, clears D_80146866, D_80146875 and D_80146874, then chooses resolveFrontSelection
 * kind 0x85 when D_80146254 reads 3 and 0x8B otherwise, toggling mode bit 0x80
 * in both arms. Sub-state 30, while D_80143BB0 differs from 2, handles progress
 * 0x64 by clearing progress, advancing to 0x1F, calling setFrontLocalMode(0xD),
 * func_801C16B8 and func_8015D554(0, 1, 4, 0x1E), and progress 0x65 by
 * releasing and clearing progress, D_80146875 and D_80146874. Sub-state 31 runs
 * func_801636A0(0, 1) and advances to 0x20; sub-state 32 clears D_8014832E on a
 * clear frontModeGateState gate and advances to 0x21 when the low byte of func_80163EA0
 * is non-zero; sub-state 33 sets mode 0xE and bank 0x1F and advances to 0x22;
 * sub-state 34, on a clear gate, queues activateFrontendSelection(0x11, 0x64, 8), dispatches
 * action 0xA, arms D_80143BB0 with 2 and advances to 0x23; sub-state 35 releases
 * and clears D_80146875 and D_80146874 when D_80143BB0 is not 2. It takes no
 * arguments and returns nothing; its 0x18-byte frame keeps $ra and $s0. The
 * span is a complete function with its own prologue and one jr $ra, holds no
 * byte-identical copy in the payload set, and was written directly from the
 * original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSubstateCueLadder(void) {
  switch (D_80146875) {
  case 0:
    D_80146875 = 1;
    resolveFrontSelection(0xF, 0x360000, 0x500000, 0x80);
    break;
  case 1:
    D_8014832E = 0x1F;
    D_80146875 = 2;
    break;
  case 2:
    if (g_ScenarioProgress == 8) {
      D_80146258 |= 6;
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 4);
    }
    break;
  case 3:
  case 4:
    break;
  case 5:
    func_801BE1B0(1);
    D_80146875 = 6;
    break;
  case 6:
    if (g_ScenarioProgress == 0x22) {
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 5);
      setSharedFlagBit(D_8014686C, 6);
      D_80146258 ^= 0xB0;
      resolveFrontSelection(0x1A, 0x310000, 0x4B0000, 0x85);
    }
    break;
  case 7:
    func_801BE1B0(2);
    D_80146875 = 8;
    break;
  case 8:
    if (g_ScenarioProgress == 0x22) {
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146874 = 0;
      D_80146875 = 0;
      setSharedFlagBit(D_8014686C, 5);
      setSharedFlagBit(D_8014686C, 6);
      D_80146258 ^= 0xB0;
      resolveFrontSelection(0x1A, 0x310000, 0x4B0000, 0x85);
    }
    break;
  case 9:
  case 10:
  case 11:
  case 12:
  case 13:
  case 14:
  case 15:
  case 16:
  case 17:
  case 18:
  case 19:
    break;
  case 20:
    if (g_ScenarioProgress == 0x1E) {
      D_80146866 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
      if (D_80146254 == 3) {
        D_80146258 ^= 0x80;
        resolveFrontSelection(0x1A, 0x310000, 0x4B0000, 0x85);
      } else {
        D_80146258 ^= 0x80;
        resolveFrontSelection(0x1A, 0x310000, 0x4B0000, 0x8B);
      }
    }
    break;
  case 21:
  case 22:
  case 23:
  case 24:
  case 25:
  case 26:
  case 27:
  case 28:
  case 29:
    break;
  case 30:
    if (D_80143BB0 != 2) {
      u8 *progress = &g_ScenarioProgress;

      if (*progress == 0x64) {
        *progress = 0;
        D_80146875 = 0x1F;
        setFrontLocalMode(0xD);
        func_801C16B8();
        func_8015D554(0, 1, 4, 0x1E);
      } else if (*progress == 0x65) {
        releaseFrontendOverlay();
        *progress = 0;
        D_80146875 = 0;
        D_80146874 = 0;
      }
    }
    break;
  case 31:
    func_801636A0(0, 1);
    D_80146875 = 0x20;
    break;
  case 32:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      if ((u8)func_80163EA0() != 0) {
        D_80146875 = 0x21;
      }
    }
    break;
  case 33:
    setFrontLocalMode(0xE);
    D_8014832E = 0x1F;
    D_80146875 = 0x22;
    break;
  case 34:
    if (frontModeGateState == 0) {
      activateFrontendSelection(0x11, 0x64, 8);
      startFrontendAction(0xA);
      D_80143BB0 = 2;
      D_80146875 = 0x23;
    }
    break;
  case 35:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
