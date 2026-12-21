#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80143C40 @kind data */
extern u16 frontModeGateState;
/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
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

void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_8015D300(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
void func_8015D404(u32 arg0, s32 arg1);
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);
void func_801BE1B0(u32 arg0);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
void func_801C601C(u32 arg0);

/* @source 0x801F87C4
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over thirty-six values through the overlay-local jump table
 * at 0x801F6C94 (payload offset 0x94), where values 0, 7-0x18 and 0x1E fall to
 * the shared epilogue untouched. Sub-state 1 advances to 2. Sub-state 2 starts
 * audio action 0xD through startFrontendAction, latches the shared phase byte
 * D_80143BB0 to 2 and advances to 3. Sub-state 3, once D_80143BB0 reads
 * anything other than 2, stores 0x1E into g_ScenarioProgress and advances to 4.
 * Sub-state 4 advances to 5 and calls func_801BE1B0(6). Sub-state 5, once
 * g_ScenarioProgress reads 0x23, stores 4 into D_80146866, 1 into scenarioWindowState
 * and 6 into the sub-state byte, requests the shared selector context bundle
 * resolveFrontSelection(0x34, 0x850000, 0x100000, 0x87) and stores 0x3B in the shared
 * cue byte D_80143F1F. Sub-state 6 runs the shared overlay release helper
 * releaseFrontendOverlay, clears g_ScenarioProgress, D_80146866 and D_80146875 and sets
 * the shared primary state byte D_80146874 to 5. Sub-state 0x19 starts audio
 * action 0xD, latches D_80143BB0 to 2 and advances to 0x1A. Sub-state 0x1A,
 * once D_80143BB0 reads anything other than 2, stores 0x28 into
 * g_ScenarioProgress, calls func_801C601C(1) and advances to 0x1B. Sub-state
 * 0x1B calls func_801BE1B0(8) and advances to 0x1C. Sub-state 0x1C, once
 * g_ScenarioProgress reads 0x2C, advances to 0x1D, stores 0x2D into
 * g_ScenarioProgress and calls func_8015D404(0, 2). Sub-state 0x1D, once
 * g_ScenarioProgress reads 0x32, runs activateFrontendSelection(0x39, 0x64, 8) and advances
 * to 0x1F. Sub-state 0x1F, once g_ScenarioProgress reads 0x50, calls
 * func_8015D404(0, 1), sets front-end mode 0xD through setFrontLocalMode and
 * advances to 0x20. Sub-state 0x20, once the shared gate halfword frontModeGateState
 * reads zero, clears the shared effect-bank byte D_8014832E, runs
 * func_8015D300(0, 3, 0x64, 0x64), starts audio action 0x13, latches D_80143BB0
 * to 2 and advances to 0x21. Sub-state 0x21, once D_80143BB0 reads anything
 * other than 2, sets bit 8 of the shared flag word D_8014686C, calls
 * dispatchSceneHandler(0), advances to 0x22 and stores 0x51 into g_ScenarioProgress.
 * Sub-state 0x22, once D_80143BB0 reads zero, stores 5 into D_80146866,
 * advances to 0x23, requests the shared selector context bundle
 * resolveFrontSelection(0x34, 0x850000, 0x150000, 0x89) and stores 0x38 in D_80143F1F.
 * Sub-state 0x23 sets bit 9 of the shared flag word, toggles bit 5 of the shared
 * mode halfword D_80146258, runs the release helper and clears g_ScenarioProgress,
 * scenarioWindowState, D_80146866, D_80146867, D_80146875 and D_80146874. It takes no
 * arguments and returns nothing; the 0x18-byte frame only keeps $ra across the
 * calls and the shared epilogue carries every case's trailing jump. Its 976
 * bytes were written from the `switch (D_80146875)` jump-table spelling of the
 * exact siblings audioStartAction23Phase (0x801F96E0) and
 * stateFrontMode0D (0x801F8CAC) together with the action-start, progress-gated
 * and context-request statement shapes of audioStartAction5Phase (0x801F8430)
 * and stateRequestContext34Phase (0x801F8564), with this span's own case set,
 * action ids 0xD and 0x13, progress constants, flag bits, cell addresses,
 * context bundles and helper arguments read from its bytes. The name records
 * the evidenced audio action 0xD start that sub-states 2 and 0x19 perform.
 * Case 0 is written as an explicit empty case so the generated table stays
 * indexed from zero, which is what the original's bound of 0x24 and
 * epilogue entry 0 encode.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioStartAction0D(void) {
  switch (D_80146875) {
  case 0:
    break;
  case 1:
    D_80146875 = 2;
    break;
  case 2:
    startFrontendAction(0xD);
    D_80143BB0 = 2;
    D_80146875 = 3;
    break;
  case 3:
    if (D_80143BB0 != 2) {
      g_ScenarioProgress = 0x1E;
      D_80146875 = 4;
    }
    break;
  case 4:
    D_80146875 = 5;
    func_801BE1B0(6);
    break;
  case 5:
    if (g_ScenarioProgress == 0x23) {
      D_80146866 = 4;
      scenarioWindowState = 1;
      D_80146875 = 6;
      resolveFrontSelection(0x34, 0x850000, 0x100000, 0x87);
      D_80143F1F = 0x3B;
    }
    break;
  case 6:
    releaseFrontendOverlay();
    g_ScenarioProgress = 0;
    D_80146866 = 0;
    D_80146875 = 0;
    D_80146874 = 5;
    break;
  case 0x19:
    startFrontendAction(0xD);
    D_80143BB0 = 2;
    D_80146875 = 0x1A;
    break;
  case 0x1A:
    if (D_80143BB0 != 2) {
      g_ScenarioProgress = 0x28;
      func_801C601C(1);
      D_80146875 = 0x1B;
    }
    break;
  case 0x1B:
    func_801BE1B0(8);
    D_80146875 = 0x1C;
    break;
  case 0x1C: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 0x2C) {
      D_80146875 = 0x1D;
      *progress = 0x2D;
      func_8015D404(0, 2);
    }
    break;
  }
  case 0x1D:
    if (g_ScenarioProgress == 0x32) {
      activateFrontendSelection(0x39, 0x64, 8);
      D_80146875 = 0x1F;
    }
    break;
  case 0x1F:
    if (g_ScenarioProgress == 0x50) {
      func_8015D404(0, 1);
      setFrontLocalMode(0xD);
      D_80146875 = 0x20;
    }
    break;
  case 0x20:
    if (frontModeGateState == 0) {
      D_8014832E = 0;
      func_8015D300(0, 3, 0x64, 0x64);
      startFrontendAction(0x13);
      D_80143BB0 = 2;
      D_80146875 = 0x21;
    }
    break;
  case 0x21:
    if (D_80143BB0 != 2) {
      setSharedFlagBit(D_8014686C, 8);
      dispatchSceneHandler(0);
      D_80146875 = 0x22;
      g_ScenarioProgress = 0x51;
    }
    break;
  case 0x22:
    if (D_80143BB0 == 0) {
      D_80146866 = 5;
      D_80146875 = 0x23;
      resolveFrontSelection(0x34, 0x850000, 0x150000, 0x89);
      D_80143F1F = 0x38;
    }
    break;
  case 0x23:
    setSharedFlagBit(D_8014686C, 9);
    D_80146258 ^= 0x20;
    releaseFrontendOverlay();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  }
}
