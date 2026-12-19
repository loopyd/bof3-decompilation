#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: this handler starts and
 * re-checks its front-end steps against the value 2 and clears its release
 * arms only when this byte reads 0.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared halfword of the main executable: the progress 0xC8 arm stores 7 in
 * it.
 * @source 0x80143B90 @kind data
 */
extern u16 D_80143B90;

/* Shared header gate halfword of the main executable: the substates that start
 * the scripted motion run only while it reads 0.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode byte of the main executable: the selector-context kind
 * arms branch on whether it reads 2 or 3.
 * @source 0x80146254 @kind data
 */
extern u8 D_80146254;

/* Shared scenario progress byte of the main executable, read and cleared by
 * the progress-driven arms.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: cleared by the release arms.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: cleared by the release arms and
 * set by the progress seeding arms.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: cleared by the release arms.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared primary scenario state byte of the main executable: the release arms
 * request primary state 0.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared effect bank byte of the main executable: the motion arms clear it.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared main-RAM byte of the main executable: cleared by the progress 0xC8
 * arm.
 * @source 0x80148650 @kind data
 */
extern u8 D_80148650;

/* Shared signed main-RAM byte of the main executable: the progress 0xC8 arm
 * stores -2 in it.
 * @source 0x8014865C @kind data
 */
extern s8 D_8014865C;

/* Shared main-RAM byte of the main executable: the progress 0xC8 arm stores 1
 * in it.
 * @source 0x80148698 @kind data
 */
extern u8 D_80148698;

/* Shared main-RAM byte of the main executable: cleared by the progress 0xC8
 * arm.
 * @source 0x80148699 @kind data
 */
extern u8 chargeAmountState;

/* Shared front-end mode helper of the main executable.
 * @source 0x8014ECAC @kind function
 */
extern void setFrontLocalMode(u16 arg0);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* Shared four-argument state request helper of the main executable.
 * @source 0x8015D554 @kind function
 */
extern void func_8015D554(u32 arg0, u32 arg1, u32 arg2, u32 arg3);

/* Shared front-end cue queue helper of the main executable.
 * @source 0x80161C20 @kind function
 */
extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape);

/* Shared two-argument helper of the main executable.
 * @source 0x801636A0 @kind function
 */
extern void func_801636A0(u32 arg0, u32 arg1);

/* Shared effect helper of the main executable: its low byte gates the
 * substates that advance past the effect check.
 * @source 0x80163EA0 @kind function
 */
extern u32 func_80163EA0(void);

/* Shared front selector/context setter of the shared executable, outside this
 * payload: it seeds a context with a selection seed, two context words and a
 * kind.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* Shared helper of the main executable called after the motion arms clear the
 * effect bank byte.
 * @source 0x801C16B8 @kind function
 */
extern void func_801C16B8(void);

/* @source 0x801FCEC0
 * @behavior Twenty-five-arm handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x19 before the overlay-local jump table at 0x801F715C (payload
 * offset 0x55C) selects the arm; unhandled sub-states 1, 4, 6 through 9, 0xE
 * through 0x13 and any out-of-range value return untouched.
 *
 * Sub-state 0 reads the shared scenario progress byte g_ScenarioProgress
 * (0x80146864) through a local pointer: at 0x64 it sets front-end mode 0xD
 * through setFrontLocalMode (0x8014ECAC), clears the progress byte and advances
 * the sub-state byte to 0x14; a second check of the progress byte at 0x65
 * clears it together with scenarioWindowState (0x80146865) and D_80146866 (0x80146866),
 * runs the front-end release helper releaseFrontendOverlay (0x8015C058), clears the
 * sub-state byte and requests primary state 0 by clearing D_80146874
 * (0x80146874).
 *
 * Sub-state 2 returns while D_80143BB0 (0x80143BB0) reads 2; otherwise it
 * reads g_ScenarioProgress: at 0xC8 it stores -2 in the shared signed byte
 * D_8014865C (0x8014865C), stores 1 in D_80148698 (0x80148698), stores 7 in
 * the shared halfword D_80143B90 (0x80143B90), clears D_80148650 (0x80148650)
 * and chargeAmountState (0x80148699) and advances the sub-state byte to 3; at 0xC9 it
 * clears the progress byte, scenarioWindowState and D_80146866 and joins the release
 * tail that runs releaseFrontendOverlay and clears D_80146875 and D_80146874.
 *
 * Sub-state 3 clears g_ScenarioProgress, scenarioWindowState, D_80146866 and
 * D_80146867 (0x80146867) and runs the release tail only while D_80143BB0
 * reads 0.
 *
 * Sub-state 5 keeps the address of g_ScenarioProgress and the address of
 * D_80146875 in two local pointers across its calls: at progress 0x64 it stores
 * sub-state 1, clears the progress byte, stores 2 in D_80146866, sets
 * front-end mode 0xD through setFrontLocalMode and stores sub-state 0xA; a second
 * check of the progress byte at 0x65 clears it and scenarioWindowState and D_80146866
 * and runs the release tail.
 *
 * Sub-states 0xA and 0x14 share the scripted-motion tail: each returns while
 * the shared header gate halfword frontModeGateState (0x80143C40) reads nonzero,
 * clears the shared effect bank byte D_8014832E (0x8014832E), runs func_801C16B8
 * (0x801C16B8), advances the sub-state byte to 0xB or 0x15 and requests
 * func_8015D554 (0x8015D554) with (0, 0, 4, 0x1E). Sub-state 0xB runs
 * func_801636A0 (0x801636A0) with (0, 1) and advances the sub-state byte to
 * 0xC. Sub-state 0xC advances the sub-state byte to 0xD only when the low byte
 * of func_80163EA0 (0x80163EA0) is nonzero.
 *
 * Sub-states 0xD and 0x17 both return unless D_80146254 (0x80146254) reads 2
 * or 3; the 2 arm seeds resolveFrontSelection (0x8019FA28) with context words
 * 0x500000 and 0x50000 and kind 0x88, the 3 arm with context words 0x510000
 * and 0x80000 and kind 0x89, both with selection seed 0xA; either path stores
 * 8 in D_80146866, advances the sub-state byte to 0x18, seeds the context and
 * queues front-end cue activateFrontendSelection (0x80161C20) with selection id 7, level
 * 0x64 and shape 8.
 *
 * Sub-state 0x18 returns unless g_ScenarioProgress reads 1; otherwise it
 * clears scenarioWindowState, D_80146866 and D_80146867 and runs the release tail.
 *
 * The function takes no arguments and returns nothing; its 0x20-byte frame
 * keeps $ra, $s1 and $s0, the two saved registers holding the progress and
 * sub-state pointers across the calls of sub-state 5. The payload refers to
 * 0x801FCEC0 through exactly one word, the pointer at 0x801FE304: no `jal` or
 * `j` immediate targets it, and that word is entry 26 of the contiguous
 * code-pointer run based at 0x801FE29C that the exact dispatcher
 * callProgressTableHandler (0x801F7FC4) indexes with the shared scenario
 * progress byte D_80146872. No byte-identical copy of these 0x3CC bytes exists
 * in any of the 396 EMI payloads under `out/binaries/emi`, so the clone lever
 * is declined on measurement. The body was seeded from the exact in-target
 * sibling runCompletionModeSeeding (0x801FC898) and adjusted from this span's
 * own bytes, including its separate sub-state 5 pointer pair and its shared
 * scripted-motion and selector-context tails.
 * @status partial
 * @match 88.48
 * @residual 215/243 instructions (964 vs 972 bytes); first mismatch is the jump-table address because the .rodata placement is held out for this shape probe; the sole body difference is the sub-state 0xD branch layout, where the shared D_80146254 check compiles as bne to the shared check block with the 2 arm inline instead of the original beq to the 2 arm with the check block falling through to the epilogue jump. */
void runCompletionStateSeeding(void) {
  switch (D_80146875) {
  case 0: {
    u8 *progress;

    progress = &g_ScenarioProgress;
    if (*progress == 0x64) {
      *progress = 0;
      setFrontLocalMode(0xD);
      D_80146875 = 0x14;
    }
    if (*progress == 0x65) {
      *progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 0x14:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    func_801C16B8();
    D_80146875 = 0x15;
    func_8015D554(0, 0, 4, 0x1E);
    break;
  case 0x15:
    func_801636A0(0, 1);
    D_80146875 = 0x16;
    break;
  case 0x16:
    if ((u8)func_80163EA0() != 0) {
      D_80146875 = 0x17;
    }
    break;
  case 0x17: {
    if (D_80146254 == 2) {
      D_80146866 = 8;
      D_80146875 = 0x18;
      resolveFrontSelection(0xA, 0x500000, 0x50000, 0x88);
      activateFrontendSelection(7, 0x64, 8);
    } else if (D_80146254 == 3) {
      D_80146866 = 8;
      D_80146875 = 0x18;
      resolveFrontSelection(0xA, 0x510000, 0x80000, 0x89);
      activateFrontendSelection(7, 0x64, 8);
    }
    break;
  }
  case 0x18:
    if (g_ScenarioProgress != 1) {
      break;
    }
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 2: {
    u8 *progress;

    if (D_80143BB0 == 2) {
      break;
    }
    progress = &g_ScenarioProgress;
    if (*progress == 0xC8) {
      D_8014865C = -2;
      D_80148698 = 1;
      D_80143B90 = 7;
      D_80148650 = 0;
      chargeAmountState = 0;
      D_80146875 = 3;
    } else if (*progress == 0xC9) {
      *progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 3:
    if (D_80143BB0 != 0) {
      break;
    }
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 5: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress == 0x64) {
      u8 *substate = &D_80146875;

      *substate = 1;
      *progress = 0;
      D_80146866 = 2;
      setFrontLocalMode(0xD);
      *substate = 0xA;
    }
    if (*progress == 0x65) {
      *progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 0xA:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    func_801C16B8();
    D_80146875 = 0xB;
    func_8015D554(0, 0, 4, 0x1E);
    break;
  case 0xB:
    func_801636A0(0, 1);
    D_80146875 = 0xC;
    break;
  case 0xC:
    if ((u8)func_80163EA0() != 0) {
      D_80146875 = 0xD;
    }
    break;
  case 0xD:
    if (D_80146254 == 2) {
      D_80146866 = 8;
      D_80146875 = 0x18;
      resolveFrontSelection(0xA, 0x500000, 0x50000, 0x88);
      activateFrontendSelection(7, 0x64, 8);
    } else if (D_80146254 == 3) {
      D_80146866 = 8;
      D_80146875 = 0x18;
      resolveFrontSelection(0xA, 0x510000, 0x80000, 0x89);
      activateFrontendSelection(7, 0x64, 8);
    }
    break;
  }
}
