#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: the handler starts and
 * re-checks its front-end steps against the value 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared header gate halfword of the main executable: two substates run only
 * while it reads 0.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode halfword of the main executable: the start arm raises
 * mode bit 0x80.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, read and written by
 * the middle substates.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the third substate sets it to
 * 1.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared scenario flag word of the main executable: passed to the flag helper
 * and rewritten by the bit-clear and bit-set main-executable helpers.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared main-RAM byte of the main executable: the fifth substate sets bit 0
 * with ori.
 * @source 0x80146871 @kind data
 */
extern u8 sharedFrontFlagState;

/* Shared primary scenario state byte of the main executable: the closing arm
 * requests primary state 0.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared effect bank byte of the main executable: this handler clears it and
 * later arms it to 0x1F.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared front-end mode helper of the main executable: it sets the front-end
 * record mode named by its argument.
 * @source 0x8014ECAC @kind function
 */
extern void setFrontLocalMode(u16 arg0);

/* Shared front-end action helper of the main executable: it starts the action
 * its argument ids.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared helper of the main executable called by the fifth substate before it
 * advances progress.
 * @source 0x80153DE8 @kind function
 */
extern void func_80153DE8(void);

/* Shared scenario flag helper of the main executable: it consumes the shared
 * flag word and the bit argument.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared front-end record release helper of the main executable.
 * @source 0x8015D404 @kind function
 */
extern void func_8015D404(u32 arg0, s32 arg1);

/* Shared front-end cue queue helper of the main executable.
 * @source 0x80161C20 @kind function
 */
extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape);

/* Shared front selector/context setter of the shared executable, outside this
 * payload: it seeds a context with a selection seed, two context words and a
 * kind.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* Shared helper of the main executable called at the end of the closing arm.
 * @source 0x801A78F8 @kind function
 */
extern void func_801A78F8(void);

/* @source 0x801FC488
 * @behavior Nine-step handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 10 before the overlay-local jump table at 0x801F70B4 (payload offset
 * 0x4B4) selects the arm; sub-states 1, 2, 6 and any other out-of-range value
 * return untouched.
 *
 * Sub-state 0 advances the sub-state byte to 3, releases the front-end records
 * through func_8015D404 (0x8015D404) with (0, 0), queues the front-end cue
 * activateFrontendSelection (0x80161C20) with selection id 0x11, level 0x64 and shape 8,
 * clears the shared effect bank byte D_8014832E (0x8014832E), raises mode bit
 * 0x80 of the shared halfword D_80146258 (0x80146258), then joins the shared
 * tail that starts front-end action 0x10 through startFrontendAction (0x80150224)
 * and latches the shared phase byte D_80143BB0 (0x80143BB0) to 2.
 *
 * Sub-state 3 returns while D_80143BB0 still reads 2, otherwise sets the
 * shared main-RAM byte D_80146866 (0x80146866) to 1, advances the sub-state
 * byte to 4, calls the flag helper setSharedFlagBit (0x8015B580) with the shared
 * flag word D_8014686C (0x8014686C) and bit 0x3E, and seeds the front selector
 * context through resolveFrontSelection (0x8019FA28) with seed 0xD, context
 * words 0x80000 and 0x530000 and kind 0x81.
 *
 * Sub-state 4 returns unless g_ScenarioProgress (0x80146864) reads 7, then
 * sets front-end mode 0xD through setFrontLocalMode (0x8014ECAC) and advances the
 * sub-state byte to 5. Sub-state 5 returns while the shared header gate
 * halfword frontModeGateState (0x80143C40) reads nonzero; otherwise it clears
 * D_8014832E, advances the sub-state byte to 7, raises bit 0 of sharedFrontFlagState
 * (0x80146871), runs func_80153DE8 (0x80153DE8), stores 8 in g_ScenarioProgress
 * and joins the shared tail that starts front-end action 0x1C through
 * startFrontendAction and latches D_80143BB0 to 2.
 *
 * Sub-state 7 returns while D_80143BB0 reads 2, then sets front-end mode 0xE
 * through setFrontLocalMode, arms D_8014832E to 0x1F and advances the sub-state
 * byte to 8. Sub-state 8 returns while frontModeGateState reads nonzero, then stores 9
 * in both g_ScenarioProgress and D_80146875. Sub-state 9 returns unless
 * g_ScenarioProgress reads 0x14; otherwise it clears D_80146875, the shared
 * primary state byte D_80146874 (0x80146874) and D_8014832E, seeds the front
 * selector context through resolveFrontSelection with seed 0xF, context words
 * 0x360000 and 0x500000 and kind 0, and runs func_801A78F8 (0x801A78F8).
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps only $ra. The payload refers to 0x801FC488 through exactly one word,
 * the pointer at 0x801FE2E0: no `jal` or `j` immediate targets it, and that
 * word is entry 17 of the contiguous code-pointer run based at 0x801FE29C that
 * the exact dispatcher callProgressTableHandler (0x801F7FC4) indexes with the
 * shared scenario progress byte D_80146872. No byte-identical copy of these
 * 0x22C bytes exists in any of the 396 EMI payloads under `out/binaries/emi`,
 * so the clone lever is declined on measurement. The body is written from its
 * original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runCue11SelectorContext(void) {
  switch (D_80146875) {
  case 0:
    D_80146875 = 3;
    func_8015D404(0, 0);
    activateFrontendSelection(0x11, 0x64, 8);
    D_8014832E = 0;
    D_80146258 |= 0x80;
    startFrontendAction(0x10);
    D_80143BB0 = 2;
    break;
  case 3:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146866 = 1;
    D_80146875 = 4;
    setSharedFlagBit(D_8014686C, 0x3E);
    resolveFrontSelection(0xD, 0x80000, 0x530000, 0x81);
    break;
  case 4:
    if (g_ScenarioProgress != 7) {
      break;
    }
    setFrontLocalMode(0xD);
    D_80146875 = 5;
    break;
  case 5:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    D_80146875 = 7;
    sharedFrontFlagState |= 1;
    func_80153DE8();
    g_ScenarioProgress = 8;
    startFrontendAction(0x1C);
    D_80143BB0 = 2;
    break;
  case 7:
    if (D_80143BB0 == 2) {
      break;
    }
    setFrontLocalMode(0xE);
    D_8014832E = 0x1F;
    D_80146875 = 8;
    break;
  case 8:
    if (frontModeGateState != 0) {
      break;
    }
    g_ScenarioProgress = 9;
    D_80146875 = 9;
    break;
  case 9:
    if (g_ScenarioProgress != 0x14) {
      break;
    }
    D_80146875 = 0;
    D_80146874 = 0;
    D_8014832E = 0;
    resolveFrontSelection(0xF, 0x360000, 0x500000, 0);
    func_801A78F8();
    break;
  }
}
