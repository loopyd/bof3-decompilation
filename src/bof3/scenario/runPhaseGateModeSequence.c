#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: this handler starts its
 * two front-end action steps only while it differs from 2 and re-reads it in
 * the closing substate.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared header gate halfword of the main executable: two substates run only
 * while it reads 0.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared scenario progress byte of the main executable, read in the first
 * substate and cleared by its two progress arms.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared primary scenario state byte of the main executable: the release tail
 * requests primary state 0.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared effect bank byte of the main executable: this handler clears it
 * before its effect check and arms it to 0x1F when it changes front-end mode.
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

/* Shared two-argument helper of the main executable called by the second
 * substate.
 * @source 0x801636A0 @kind function
 */
extern void func_801636A0(u32 arg0, u32 arg1);

/* Shared effect helper of the main executable: its low byte gates the third
 * substate.
 * @source 0x80163EA0 @kind function
 */
extern u32 func_80163EA0(void);

/* Shared helper of the main executable called by the first substate after its
 * front-end mode change.
 * @source 0x801C16B8 @kind function
 */
extern void func_801C16B8(void);

/* @source 0x801FC6B4
 * @behavior Six-step handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 6 before the overlay-local jump table at 0x801F70DC (payload offset
 * 0x4DC) selects the arm; any other sub-state returns untouched.
 *
 * Sub-state 0 returns while the shared phase byte D_80143BB0 (0x80143BB0)
 * reads 2. Otherwise it reads the shared scenario progress byte
 * g_ScenarioProgress (0x80146864): at 0x64 it clears that byte, advances the
 * sub-state to 1, sets front-end mode 0xD through setFrontLocalMode (0x8014ECAC),
 * runs func_801C16B8 (0x801C16B8) and requests func_8015D554 (0x8015D554)
 * with (0, 0, 4, 0x1E); at 0x65 it runs the front-end release helper
 * releaseFrontendOverlay (0x8015C058), clears the progress byte and the shared main-RAM
 * bytes scenarioWindowState (0x80146865) and D_80146866 (0x80146866), then joins the
 * closing tail that clears D_80146875 and requests primary state 0 by clearing
 * D_80146874 (0x80146874); any other progress value returns untouched.
 *
 * Sub-state 1 runs func_801636A0 (0x801636A0) with (0, 1) and advances the
 * sub-state to 2. Sub-state 2 returns while the shared header gate halfword
 * frontModeGateState (0x80143C40) reads nonzero, clears the shared effect bank byte
 * D_8014832E (0x8014832E), runs func_80163EA0 (0x80163EA0) and advances the
 * sub-state to 3 only when its low byte is nonzero. Sub-state 3 sets front-end
 * mode 0xE through setFrontLocalMode, arms D_8014832E to 0x1F and advances the
 * sub-state to 4. Sub-state 4 returns while frontModeGateState reads nonzero, queues
 * front-end cue activateFrontendSelection (0x80161C20) with selection id 0x1B, level 0x64
 * and shape 8, starts front-end action 0xA through startFrontendAction (0x80150224),
 * latches D_80143BB0 to 2 and advances the sub-state to 5. Sub-state 5 returns
 * while D_80143BB0 still reads 2 and otherwise runs releaseFrontendOverlay and joins the
 * closing tail that clears D_80146875 and D_80146874.
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the address of g_ScenarioProgress
 * across the calls of sub-state 0. The payload refers to 0x801FC6B4 through
 * exactly one word, the pointer at 0x801FE2E4: no `jal` or `j` immediate
 * targets it, and that word is entry 18 of the contiguous code-pointer run
 * based at 0x801FE29C that the exact dispatcher callProgressTableHandler
 * (0x801F7FC4) indexes with the shared scenario progress byte D_80146872. No
 * byte-identical copy of these 0x1DC bytes exists in any of the 396 EMI
 * payloads under `out/binaries/emi`, so the clone lever is declined on
 * measurement. The body is written from its original bytes; the switch form,
 * gate and release-tail shapes follow the exact runPrimaryState3Sequence
 * sibling of the scenario family.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPhaseGateModeSequence(void) {
  switch (D_80146875) {
  case 0:
    if (D_80143BB0 == 2) {
      break;
    }
    {
      u8 *progress = &g_ScenarioProgress;

      if (*progress == 0x64) {
        *progress = 0;
        D_80146875 = 1;
        setFrontLocalMode(0xD);
        func_801C16B8();
        func_8015D554(0, 0, 4, 0x1E);
      } else if (*progress == 0x65) {
        releaseFrontendOverlay();
        *progress = 0;
        scenarioWindowState = 0;
        D_80146866 = 0;
        D_80146875 = 0;
        D_80146874 = 0;
      }
    }
    break;
  case 1:
    func_801636A0(0, 1);
    D_80146875 = 2;
    break;
  case 2:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    if ((func_80163EA0() & 0xFF) == 0) {
      break;
    }
    D_80146875 = 3;
    break;
  case 3:
    setFrontLocalMode(0xE);
    D_8014832E = 0x1F;
    D_80146875 = 4;
    break;
  case 4:
    if (frontModeGateState != 0) {
      break;
    }
    activateFrontendSelection(0x1B, 0x64, 8);
    startFrontendAction(0xA);
    D_80143BB0 = 2;
    D_80146875 = 5;
    break;
  case 5:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  }
}
