#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: sub-state 0 latches it to
 * 2 and the mid substates return while it reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared main-RAM byte of the main executable: the closing arms mirror the
 * substate selector value 0xFF here after seeding the selector context.
 * @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Shared front-end mode halfword of the main executable: the closing arm
 * toggles mode bit 0x80.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, read and written by
 * the gated substates.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: cleared by the release arms.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: set by the sound-cue arm and
 * cleared by the release arms.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared scenario flag word of the main executable: passed to the resident
 * flag helpers and the selector-context seed.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: the release arms
 * request primary state 0 and one arm requests primary state 9.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared front-end action helper of the main executable.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* Shared scenario flag helper of the main executable that clears bit 0x10 of
 * the shared flag word.
 * @source 0x8015B5A8 @kind function
 */
extern void clearSharedFlagBit(u32 arg0, s32 arg1);

/* Shared scenario flag test helper of the main executable: returns whether the
 * requested flag bit is set or unset depending on its argument.
 * @source 0x8015B5D4 @kind function
 */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1);

/* Shared resident front-end sound-cue dispatcher of the main executable.
 * @source 0x8015DF18 @kind function
 */
extern void queueFrontendCue(u16 cue);

/* Shared front selector/context setter of the shared executable, outside this
 * payload.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* Shared window opener of the main executable.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end record release helper of the main executable.
 * @source 0x801C601C @kind function
 */
extern void func_801C601C(u32 arg0);

/* @source 0x801FB218
 * @behavior Thirty-two-arm handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x20 before the overlay-local jump table at 0x801F6F64 (payload
 * offset 0x364) selects the arm; sub-states 5 through 10, 0xE through 0x13,
 * 0x16 through 0x18, 0x1A through 0x1D and any out-of-range value return
 * untouched.
 *
 * Sub-state 0 stores 0xA in the shared scenario progress byte
 * g_ScenarioProgress (0x80146864), starts front-end action 0x18 through
 * startFrontendAction (0x80150224), latches the shared phase byte D_80143BB0
 * (0x80143BB0) to 2 and advances the sub-state byte to 1. Sub-state 1 returns
 * while D_80143BB0 reads 2 and otherwise advances the sub-state byte to 2.
 *
 * Sub-state 2 reads g_ScenarioProgress through a local pointer: at 0x14 it runs
 * the front-end release helper releaseFrontendOverlay (0x8015C058), advances the
 * sub-state byte to 0x1B, clears scenarioWindowState (0x80146865) and D_80146866
 * (0x80146866) and requests primary state 9 by storing 9 in D_80146874
 * (0x80146874); for any other progress value it advances the sub-state byte to
 * 3, calls the flag helper clearSharedFlagBit (0x8015B5A8) with the shared flag word
 * D_8014686C (0x8014686C) and bit 0x10, and stores 0xB in g_ScenarioProgress.
 *
 * Sub-state 3 opens window 8 through func_801BE1B0 (0x801BE1B0) and advances
 * the sub-state byte to 4; sub-state 4 advances the sub-state byte to 0xB and
 * returns.
 *
 * Sub-state 0xB returns unless g_ScenarioProgress reads 0x14. Otherwise it acts
 * on local pointers to D_80146875 and to the value 0xC: it advances the
 * sub-state byte to 0xC, dispatches sound cues 0x205 and 0x206 through
 * queueFrontendCue (0x8015DF18), stores 5 in D_80146866, and then tests the shared
 * flag word: when testSharedFlagBit (0x8015B5D4) with (D_8014686C, 0x12) returns 0
 * it advances the sub-state byte to 0xC, stores 6 in D_80146866 and seeds the
 * front selector context through resolveFrontSelection (0x8019FA28) with seed
 * 0x17, context words 0xF0000 and 0x280000 and kind 0x84; otherwise it tests
 * testSharedFlagBit with (D_8014686C, 0x14) and, whether that returns 0 or not,
 * stores 6 in D_80146866 and seeds resolveFrontSelection with the same seed and
 * context words, advancing the sub-state byte to 0x1E with kind 0x84 or to
 * 0x14 with kind 0x85.
 *
 * Sub-state 0xC runs func_801C601C (0x801C601C) with 3 and advances the
 * sub-state byte to 0xD. Sub-state 0xD returns unless g_ScenarioProgress reads
 * 0xA; otherwise it runs releaseFrontendOverlay, clears scenarioWindowState, D_80146866,
 * D_80146875 and D_80146874 and returns to primary state 0. Sub-state 0x14 runs
 * func_801C601C with 6 and advances the sub-state byte to 0x15. Sub-state 0x15
 * returns unless g_ScenarioProgress reads 8; otherwise it runs func_801C601C
 * with 4 and advances the sub-state byte to 0x19.
 *
 * Sub-state 0x19 returns unless g_ScenarioProgress reads 0xD; otherwise it
 * clears scenarioWindowState, D_80146866, D_80146875 and D_80146874, toggles mode bit
 * 0x80 of the shared halfword D_80146258 (0x80146258), seeds
 * resolveFrontSelection with seed 5, context words 0x300000 and 0x10000 and
 * kind 0, and stores 0xFF in D_80143F1F (0x80143F1F). Sub-state 0x1E runs
 * func_801C601C with 3 and advances the sub-state byte to 0x1F. Sub-state 0x1F
 * returns unless g_ScenarioProgress reads 0xA; otherwise it clears the same
 * four bytes without toggling the mode bit, seeds resolveFrontSelection with
 * the same seed and context words and kind 0, and stores 0xFF in D_80143F1F.
 *
 * The function takes no arguments and returns nothing; its 0x20-byte frame
 * keeps $ra, $s1 and $s0, the saved registers holding the sub-state pointer and
 * the substate value 0xC across the sound-cue calls of sub-state 0xB. The
 * payload refers to 0x801FB218 through exactly one word, the pointer at
 * 0x801FE2D0: no `jal` or `j` immediate targets it, and that word is entry 13
 * of the contiguous code-pointer run based at 0x801FE29C that the exact
 * dispatcher callProgressTableHandler (0x801F7FC4) indexes with the shared
 * scenario progress byte D_80146872. No byte-identical copy of these 0x3A4
 * bytes exists in any of the 396 EMI payloads under `out/binaries/emi`, so the
 * clone lever is declined on measurement. The body is written from its original
 * bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runCue205SelectorSequence(void) {
  switch (D_80146875) {
  case 0:
    g_ScenarioProgress = 0xA;
    startFrontendAction(0x18);
    D_80143BB0 = 2;
    D_80146875 = 1;
    break;
  case 1:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 2;
    break;
  case 2: {
    u8 *progress;

    progress = &g_ScenarioProgress;
    if (*progress == 0x14) {
      releaseFrontendOverlay();
      D_80146875 = 0x1B;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146874 = 9;
    } else {
      D_80146875 = 3;
      clearSharedFlagBit(D_8014686C, 0x10);
      *progress = 0xB;
    }
    break;
  }
  case 3:
    func_801BE1B0(8);
    D_80146875 = 4;
    break;
  case 4:
    D_80146875 = 0xB;
    break;
  case 0xB: {
    u8 *substate;
    u8 next_substate;

    if (g_ScenarioProgress != 0x14) {
      break;
    }
    substate = &D_80146875;
    next_substate = 0xC;
    *substate = next_substate;
    queueFrontendCue(0x205);
    queueFrontendCue(0x206);
    D_80146866 = 5;
    if (testSharedFlagBit(D_8014686C, 0x12) == 0) {
      *substate = next_substate;
      D_80146866 = 6;
      resolveFrontSelection(0x17, 0xF0000, 0x280000, 0x84);
    } else if (testSharedFlagBit(D_8014686C, 0x14) == 0) {
      D_80146866 = 6;
      *substate = 0x1E;
      resolveFrontSelection(0x17, 0xF0000, 0x280000, 0x84);
    } else {
      D_80146866 = 6;
      *substate = 0x14;
      resolveFrontSelection(0x17, 0xF0000, 0x280000, 0x85);
    }
    break;
  }
  case 0xC:
    func_801C601C(3);
    D_80146875 = 0xD;
    break;
  case 0xD:
    if (g_ScenarioProgress != 0xA) {
      break;
    }
    releaseFrontendOverlay();
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 0x14:
    func_801C601C(6);
    D_80146875 = 0x15;
    break;
  case 0x15:
    if (g_ScenarioProgress != 8) {
      break;
    }
    func_801C601C(4);
    D_80146875 = 0x19;
    break;
  case 0x19:
    if (g_ScenarioProgress != 0xD) {
      break;
    }
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    D_80146258 ^= 0x80;
    resolveFrontSelection(5, 0x300000, 0x10000, 0);
    D_80143F1F = 0xFF;
    break;
  case 0x1E:
    func_801C601C(3);
    D_80146875 = 0x1F;
    break;
  case 0x1F:
    if (g_ScenarioProgress != 0xA) {
      break;
    }
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    resolveFrontSelection(5, 0x300000, 0x10000, 0);
    D_80143F1F = 0xFF;
    break;
  }
}
