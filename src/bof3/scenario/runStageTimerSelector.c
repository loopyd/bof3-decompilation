#include "bof3/bof3.h"

/* Shared signed halfword of the main executable: the opening arm gates its two
 * selector lanes on it and the gate arm compares it against the published
 * work-shadow words.
 * @source 0x80145EC6 @kind data
 */
extern s16 sharedScrollXState;

/* Shared signed halfword of the main executable: the opening arm requires a
 * value below 0x24 and the gate arm below 0x2B.
 * @source 0x80145ECA @kind data
 */
extern s16 sharedScrollYState;

/* Shared work-record word of the main executable: the gate arm compares it
 * against 0x488000.
 * @source 0x80145EC8 @kind data
 */
extern u32 sharedPositionYState;

/* Shared work-record word of the main executable: the gate arm requires the
 * range 0x3E0000..0x3E0000+0x18000 in it.
 * @source 0x80145EC4 @kind data
 */
extern u32 sharedPositionXState;

/* Shared mode byte of the main executable at 0x8014933B: the opening arm
 * publishes mode 1 in it and the timer arms publish mode 2.
 * @source 0x8014933B @kind data
 */
extern u8 overlayDrawMode;

/* Shared frame counter halfword of the main executable: the timer arms count
 * it down and the opening arm clears it.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared work-shadow byte of the main executable: the opening arm stores 0x7F
 * in it.
 * @source 0x8014900F @kind data
 */
extern u8 D_8014900F;

/* Shared work-shadow byte of the main executable: the opening arm clears it.
 * @source 0x80148FDF @kind data
 */
extern u8 D_80148FDF;

/* Shared front-end phase byte of the main executable: the selector arms latch
 * it to 2 and the gated arms return while it reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared front-end gate halfword of the main executable: the advancing arm
 * returns while it is nonzero.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end arming byte of the main executable: the mode arm sets it to
 * 0x1F.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared front-end mode halfword of the main executable: the later arms raise
 * and toggle mode bit 0x80 of it.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, read and written by
 * the gated arms of this handler.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the release arms clear it.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: the selector arms store 2, 3, 4
 * or 7 in it and the release arm clears it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: the opening arm and the release
 * arms clear it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the flag arms pass it to
 * the shared flag helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared scenario flag byte of the main executable: the closing selector arm
 * raises bit 0 of it.
 * @source 0x80146871 @kind data
 */
extern u8 sharedFrontFlagState;

/* Shared primary scenario state byte of the main executable: the release arms
 * request primary state 0 and the closing arm primary state 8.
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

/* Shared helper of the main executable called by the arms that seed the
 * selector context.
 * @source 0x8015C088 @kind function
 */
extern void startFrontendSession(void);

/* Shared front-end mode setter of the main executable.
 * @source 0x8014ECAC @kind function
 */
extern void setFrontLocalMode(u16 arg0);

/* Shared resident sound-cue dispatcher of the main executable.
 * @source 0x8015DF18 @kind function
 */
extern void queueFrontendCue(u16 cue);

/* Shared scenario flag helper of the main executable.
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

/* Shared window opener of the main executable.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end record helper of the main executable.
 * @source 0x801C601C @kind function
 */
extern void func_801C601C(u32 arg0);

/* Shared front-end release helper of the main executable called by the
 * advancing arm.
 * @source 0x801C16B8 @kind function
 */
extern void func_801C16B8(void);

/* Shared scene helper of the main executable called by the middle arms.
 * @source 0x801C7A54 @kind function
 */
extern void func_801C7A54(s32 arg0);

/* Shared scene helper of the main executable called by the progress arm.
 * @source 0x801BFE34 @kind function
 */
extern void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);

/* Shared position wait helper of the main executable: the two wait arms
 * advance only while its answer is zero.
 * @source 0x8015BBA4 @kind function
 */
extern s32 func_8015BBA4(s32 arg0, s32 arg1);

/* Shared front-end step helper of the main executable.
 * @source 0x801636A0 @kind function
 */
extern void func_801636A0(u32 arg0, u32 arg1);

/* Shared front selector/context setter of the shared executable, outside this
 * payload.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* @source 0x801FA24C
 * @behavior Sixty-one-arm scenario handler over the shared sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x3D before the overlay-local jump table at 0x801F6DB4 (payload
 * offset 0x1B4) selects the arm; sub-states 7 through 13, 20 through 54 return
 * untouched.
 *
 * The opening arm holds two selector lanes over the shared signed halfwords
 * sharedScrollXState (0x80145EC6) and sharedScrollYState (0x80145ECA): when sharedScrollXState reads
 * 0x1B, and separately when it reads 0x1C, with sharedScrollYState below 0x24, it runs
 * startFrontendSession (0x8015C088), clears the frame counter halfword frontStepCountdownState
 * (0x80146876), stores 1 in the sub-state byte and in the scenario progress byte
 * g_ScenarioProgress (0x80146864), clears D_80146867 (0x80146867), stores 0x7F
 * in D_8014900F (0x8014900F), clears D_80148FDF (0x80148FDF), opens window 6
 * through func_801BE1B0 (0x801BE1B0), runs func_801C601C (0x801C601C) with 0
 * and publishes mode 1 in overlayDrawMode (0x8014933B).
 *
 * Sub-state 1 returns unless g_ScenarioProgress reads 3 and the position wait
 * helper func_8015BBA4 (0x8015BBA4) answers zero for (-0x5A, -2); otherwise it
 * advances to 2. Sub-state 2 increments frontStepCountdownState and returns while it stays
 * below 0x6E; at the bound it stores 5 in g_ScenarioProgress, clears frontStepCountdownState
 * and advances to 3, dispatches sound cue 0x200 through queueFrontendCue
 * (0x8015DF18) and publishes mode 2 in overlayDrawMode. Sub-state 3 counts
 * frontStepCountdownState against 0xB4, then dispatches sound cue 0x207, clears the counter,
 * stores 8 in g_ScenarioProgress and advances to 4. Sub-state 4 advances to 5
 * once func_8015BBA4 answers zero for (-0x3C, 2). Sub-state 5 counts frontStepCountdownState
 * against 0x6E, then clears the counter, advances to 6 and stores 0xF in
 * g_ScenarioProgress.
 *
 * Sub-state 6 returns unless g_ScenarioProgress reads 0x12; it then stores 3 in
 * D_80146866 (0x80146866), advances to 0xE, raises bit 0 of sharedFrontFlagState
 * (0x80146871), sets flag bit 9 of the shared flag word D_8014686C
 * (0x8014686C) through setSharedFlagBit (0x8015B580) and seeds the front selector
 * context through resolveFrontSelection (0x8019FA28) with (0x17, 0x480000,
 * 0x60000, 0x87). Sub-state 14 returns unless g_ScenarioProgress reads 0x14; it
 * then stores 4 in D_80146866, advances to 0xF and seeds the same selector
 * context with (0x17, 0x4B0000, 0x50000, 0x88).
 *
 * Sub-state 15 arms frontStepCountdownState with 0x78, releases the front-end records
 * through func_8015D404 (0x8015D404) with (0, 0), runs func_801636A0
 * (0x801636A0) with (0, 1) and advances to 0x10. Sub-state 16 decrements
 * frontStepCountdownState on every pass and returns while the pre-decrement value is
 * nonzero; when it was zero it dispatches sound cue 0x204 through queueFrontendCue,
 * starts action 0x13 through startFrontendAction (0x80150224), latches the shared
 * phase byte D_80143BB0 (0x80143BB0) to 2 and advances to 0x11.
 *
 * Sub-state 17 returns while D_80143BB0 reads 2; otherwise it sets the
 * front-end mode to 0xE through setFrontLocalMode (0x8014ECAC), arms the shared
 * arming byte D_8014832E (0x8014832E) to 0x1F and advances to 0x12. Sub-state 18
 * returns while the front-end gate halfword frontModeGateState (0x80143C40) is nonzero;
 * otherwise it stores 6 in g_ScenarioProgress, advances to 0x13, runs
 * func_801C16B8 (0x801C16B8), queues
 * the front-end cue activateFrontendSelection (0x80161C20) with (0x1D, 0x64, 8) and raises
 * mode bit 0x80 of the shared halfword D_80146258 (0x80146258). Sub-state 19
 * returns unless g_ScenarioProgress reads 0xB; it then runs releaseFrontendOverlay
 * (0x8015C058), stores 7 in D_80146866, clears D_80146867, clears the sub-state
 * byte and requests primary state 8 by storing 8 in D_80146874 (0x80146874).
 *
 * Sub-state 55 returns unless g_ScenarioProgress reads 0x1F; it then runs
 * func_801C601C with 1 and advances to 0x38. Sub-state 56 returns unless
 * g_ScenarioProgress reads 0x20; it then runs func_801BFE34 (0x801BFE34) with
 * (0x1E0000, 0x1A0000, 2), runs func_801C601C with 2 and advances to 0x39.
 * Sub-state 57 returns unless g_ScenarioProgress reads 0x23; it then advances to
 * 0x3A and runs func_801C7A54 (0x801C7A54) with 2. Sub-state 58 returns unless
 * g_ScenarioProgress reads 0x24; it then advances to 0x3B and toggles mode bit
 * 0x80 of D_80146258. Sub-state 59 advances to 0x3C and stores 0x28 in
 * g_ScenarioProgress. Sub-state 60 returns unless g_ScenarioProgress reads 0x28;
 * it then clears scenarioWindowState (0x80146865), D_80146866, the sub-state byte,
 * D_80146874 and frontStepCountdownState, runs releaseFrontendOverlay and sets flag bit 0xA of
 * D_8014686C through setSharedFlagBit.
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the progress-byte address across the
 * arms that re-read it. No byte-identical copy of these 0x5F8 bytes exists in
 * any of the 396 EMI payloads under `out/binaries/emi` (half span compare), so
 * the clone lever is declined on measurement. The body is written from its
 * original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runStageTimerSelector(void) {
  switch (D_80146875) {
  case 0:
    if (sharedScrollXState == 0x1B && sharedScrollYState < 0x24) {
      startFrontendSession();
      frontStepCountdownState = 0;
      D_80146875 = 1;
      g_ScenarioProgress = 1;
      D_80146867 = 0;
      D_8014900F = 0x7F;
      D_80148FDF = 0;
      func_801BE1B0(6);
      func_801C601C(0);
      overlayDrawMode = 1;
    }
    if (sharedScrollXState == 0x1C && sharedScrollYState < 0x24) {
      startFrontendSession();
      frontStepCountdownState = 0;
      D_80146875 = 1;
      g_ScenarioProgress = 1;
      D_80146867 = 0;
      D_8014900F = 0x7F;
      D_80148FDF = 0;
      func_801BE1B0(6);
      func_801C601C(0);
      overlayDrawMode = 1;
    }
    break;
  case 1:
    if (g_ScenarioProgress != 3) {
      break;
    }
    if (func_8015BBA4(-0x5A, -2) != 0) {
      break;
    }
    D_80146875 = 2;
    break;
  case 2: {
    u16 *counter = &frontStepCountdownState;

    *counter = *counter + 1;
    if (*counter < 0x6E) {
      break;
    }
    g_ScenarioProgress = 5;
    *counter = 0;
    D_80146875 = 3;
    queueFrontendCue(0x200);
    overlayDrawMode = 2;
    break;
  }
  case 3: {
    u16 *counter = &frontStepCountdownState;

    *counter = *counter + 1;
    if (*counter < 0xB4) {
      break;
    }
    queueFrontendCue(0x207);
    *counter = 0;
    g_ScenarioProgress = 8;
    D_80146875 = 4;
    break;
  }
  case 4:
    if (func_8015BBA4(-0x3C, 2) != 0) {
      break;
    }
    D_80146875 = 5;
    break;
  case 5: {
    u16 *counter = &frontStepCountdownState;

    *counter = *counter + 1;
    if (*counter < 0x6E) {
      break;
    }
    *counter = 0;
    D_80146875 = 6;
    g_ScenarioProgress = 0xF;
    break;
  }
  case 6: {
    u8 *flag;

    if (g_ScenarioProgress != 0x12) {
      break;
    }
    flag = &sharedFrontFlagState;
    D_80146866 = 3;
    D_80146875 = 0xE;
    *flag |= 1;
    setSharedFlagBit(D_8014686C, 9);
    resolveFrontSelection(0x17, 0x480000, 0x60000, 0x87);
    break;
  }
  case 14:
    if (g_ScenarioProgress != 0x14) {
      break;
    }
    D_80146866 = 4;
    D_80146875 = 0xF;
    resolveFrontSelection(0x17, 0x4B0000, 0x50000, 0x88);
    break;
  case 15:
    frontStepCountdownState = 0x78;
    func_8015D404(0, 0);
    func_801636A0(0, 1);
    D_80146875 = 0x10;
  case 16: {
    u16 *counter = &frontStepCountdownState;
    u16 remaining;

    remaining = *counter;
    *counter = remaining - 1;
    if (remaining != 0) {
      break;
    }
    queueFrontendCue(0x204);
    startFrontendAction(0x13);
    D_80143BB0 = 2;
    D_80146875 = 0x11;
    break;
  }
  case 17:
    if (D_80143BB0 == 2) {
      break;
    }
    setFrontLocalMode(0xE);
    D_8014832E = 0x1F;
    D_80146875 = 0x12;
    break;
  case 18:
    if (frontModeGateState != 0) {
      break;
    }
    g_ScenarioProgress = 6;
    D_80146875 = 0x13;
    func_801C16B8();
    activateFrontendSelection(0x1D, 0x64, 8);
    D_80146258 |= 0x80;
    break;
  case 19:
    if (g_ScenarioProgress != 0xB) {
      break;
    }
    releaseFrontendOverlay();
    D_80146866 = 7;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 8;
    break;
  case 55:
    if (g_ScenarioProgress != 0x1F) {
      break;
    }
    func_801C601C(1);
    D_80146875 = 0x38;
    break;
  case 56:
    if (g_ScenarioProgress != 0x20) {
      break;
    }
    func_801BFE34(0x1E0000, 0x1A0000, 2);
    func_801C601C(2);
    D_80146875 = 0x39;
    break;
  case 57:
    if (g_ScenarioProgress != 0x23) {
      break;
    }
    D_80146875 = 0x3A;
    func_801C7A54(2);
    break;
  case 58:
    if (g_ScenarioProgress != 0x24) {
      break;
    }
    D_80146875 = 0x3B;
    D_80146258 ^= 0x80;
    break;
  case 59:
    D_80146875 = 0x3C;
    g_ScenarioProgress = 0x28;
    break;
  case 60:
    if (g_ScenarioProgress != 0x28) {
      break;
    }
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    frontStepCountdownState = 0;
    releaseFrontendOverlay();
    setSharedFlagBit(D_8014686C, 0xA);
    break;
  }
}
