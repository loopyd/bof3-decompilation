#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: the handler starts and
 * re-checks its front-end steps against the value 2 and clears the release
 * arms only when this byte reads 0.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared halfword of the main executable: the progress 0xC8 arm stores 7 in
 * it.
 * @source 0x80143B90 @kind data
 */
extern u16 frontMainState;

/* Shared header gate halfword of the main executable: the substate that starts
 * the scripted motion runs only while it reads 0.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode byte of the main executable: the selector-context kind
 * arms branch on whether it reads 3.
 * @source 0x80146254 @kind data
 */
extern u8 D_80146254;

/* Shared scenario progress byte of the main executable, read and cleared by
 * the progress-driven arms.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: cleared by the release arms and
 * set to 5 by the progress 0x64 arms.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: cleared by the release arms and
 * set to 5 by the progress seeding arms.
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

/* Shared effect bank byte of the main executable: the motion arm clears it.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared main-RAM byte of the main executable: cleared by the progress 0xC8
 * tail.
 * @source 0x80148650 @kind data
 */
extern u8 D_80148650;

/* Shared signed main-RAM byte of the main executable: the progress 0xC8 tail
 * stores -2 in it.
 * @source 0x8014865C @kind data
 */
extern s8 D_8014865C;

/* Shared main-RAM byte of the main executable: the progress 0xC8 tail stores 1
 * in it.
 * @source 0x80148698 @kind data
 */
extern u8 D_80148698;

/* Shared main-RAM byte of the main executable: cleared by the progress 0xC8
 * tail.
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
 * substate that advances to 0x17.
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

/* Shared helper of the main executable called after the motion arm clears the
 * effect bank byte.
 * @source 0x801C16B8 @kind function
 */
extern void func_801C16B8(void);

/* @source 0x801FC898
 * @behavior Twenty-five-arm handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x19 before the overlay-local jump table at 0x801F70F4 (payload
 * offset 0x4F4) selects the arm; sub-states 1, 4, 8 through 0x13 and any
 * out-of-range value return untouched.
 *
 * Sub-state 0 reads the shared scenario progress byte g_ScenarioProgress
 * (0x80146864) once through a local pointer: at 0x64 it clears that byte,
 * stores 5 in D_80146866 (0x80146866), sets front-end mode 0xD through
 * setFrontLocalMode (0x8014ECAC) and advances the sub-state byte to 0x14; then a
 * second check of the same progress byte at 0x65 clears it together with
 * scenarioWindowState (0x80146865) and D_80146866, runs the front-end release helper
 * releaseFrontendOverlay (0x8015C058), clears the sub-state byte and requests primary
 * state 0 by clearing D_80146874 (0x80146874).
 *
 * Sub-state 2 returns while D_80143BB0 (0x80143BB0) reads 2; otherwise it
 * reads g_ScenarioProgress: at 0xC8 it stores -2 in the shared signed byte
 * D_8014865C (0x8014865C), stores 1 in D_80148698 (0x80148698), stores 7 in
 * the shared halfword frontMainState (0x80143B90), clears D_80148650 (0x80148650)
 * and chargeAmountState (0x80148699) and advances the sub-state byte to 3; at 0xC9 it
 * clears the progress byte, scenarioWindowState and D_80146866 and joins the release
 * tail that runs releaseFrontendOverlay and clears D_80146875 and D_80146874.
 *
 * Sub-states 3 and 7 share one arm: while D_80143BB0 reads 0 they clear
 * g_ScenarioProgress, scenarioWindowState, D_80146866 and D_80146867 (0x80146867) and
 * join the same release tail.
 *
 * Sub-state 5 reads g_ScenarioProgress through a local pointer: at 0x64 it
 * advances the sub-state byte to 6, clears the progress byte, stores 5 in
 * D_80146866, runs func_801C16B8 (0x801C16B8) and func_801636A0 (0x801636A0)
 * with (0, 1), and seeds the front selector context through resolveFrontSelection
 * (0x8019FA28) with seed 5, context words 0x510000 and 0x80000, and kind 0x83
 * when D_80146254 (0x80146254) reads 3 or kind 0x84 otherwise; a second check
 * of the same progress byte at 0x65 runs the release tail.
 *
 * Sub-state 6 returns unless g_ScenarioProgress reads 1; otherwise it stores
 * -2 in D_8014865C, stores 1 in D_80148698, stores 7 in frontMainState, clears
 * D_80148650 and chargeAmountState and advances the sub-state byte to 7.
 *
 * Sub-state 0x14 returns while the shared header gate halfword frontModeGateState
 * (0x80143C40) reads nonzero; otherwise it clears the shared effect bank byte
 * D_8014832E (0x8014832E), runs func_801C16B8, advances the sub-state byte to
 * 0x15 and requests func_8015D554 (0x8015D554) with (0, 0, 4, 0x1E).
 * Sub-state 0x15 runs func_801636A0 with (0, 1) and advances the sub-state
 * byte to 0x16. Sub-state 0x16 advances the sub-state byte to 0x17 only when
 * the low byte of func_80163EA0 (0x80163EA0) is nonzero. Sub-state 0x17
 * returns unless D_80146254 reads 3; otherwise it advances the sub-state byte
 * to 0x18, seeds resolveFrontSelection with seed 5, context words 0x510000 and
 * 0x80000 and kind 0x85, and queues front-end cue activateFrontendSelection (0x80161C20)
 * with selection id 7, level 0x64 and shape 8. Sub-state 0x18 returns unless
 * g_ScenarioProgress reads 1; otherwise it clears scenarioWindowState and D_80146866
 * and runs the release tail.
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the address of g_ScenarioProgress
 * across the calls of sub-state 0. The payload refers to 0x801FC898 through
 * exactly one word, the pointer at 0x801FE2EC: no `jal` or `j` immediate
 * targets it, and that word is entry 20 of the contiguous code-pointer run
 * based at 0x801FE29C that the exact dispatcher callProgressTableHandler
 * (0x801F7FC4) indexes with the shared scenario progress byte D_80146872. No
 * byte-identical copy of these 0x38C bytes exists in any of the 396 EMI
 * payloads under `out/binaries/emi`, so the clone lever is declined on
 * measurement. The body was seeded from the exact scena02 sibling
 * runCompletionSubstatesSeeding (0x801F936C), which supplies the switch form,
 * progress-pointer spelling and release-tail statement order, and adjusted
 * here from this span's own bytes: the extra D_80146866 store in the progress
 * 0x64 arms, the separate sub-states 5 and 6, and the distinct arm mappings.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runCompletionModeSeeding(void) {
  switch (D_80146875) {
  case 0: {
    u8 *progress;

    progress = &g_ScenarioProgress;
    if (*progress == 0x64) {
      *progress = 0;
      D_80146866 = 5;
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
  case 0x17:
    if (D_80146254 != 3) {
      break;
    }
    D_80146875 = 0x18;
    resolveFrontSelection(5, 0x510000, 0x80000, 0x85);
    activateFrontendSelection(7, 0x64, 8);
    break;
  case 0x18:
    if (g_ScenarioProgress == 1) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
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
      frontMainState = 7;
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
  case 5: {
    u8 *progress;
    u8 *release_progress;

    progress = &g_ScenarioProgress;
    if (*progress == 0x64) {
      D_80146875 = 6;
      *progress = 0;
      D_80146866 = 5;
      func_801C16B8();
      func_801636A0(0, 1);
      if (D_80146254 == 3) {
        resolveFrontSelection(5, 0x510000, 0x80000, 0x83);
      } else {
        resolveFrontSelection(5, 0x510000, 0x80000, 0x84);
      }
    }
    release_progress = &g_ScenarioProgress;
    if (*release_progress == 0x65) {
      *release_progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 6:
    if (g_ScenarioProgress != 1) {
      break;
    }
    D_8014865C = -2;
    D_80148698 = 1;
    frontMainState = 7;
    D_80148650 = 0;
    chargeAmountState = 0;
    D_80146875 = 7;
    break;
  case 3:
  case 7:
    if (D_80143BB0 == 0) {
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
