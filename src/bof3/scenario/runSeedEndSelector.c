#include "bof3/bof3.h"

/* Shared work-shadow word of the main executable: sub-state 1 counts it down
 * by 0x80 against the 0x14 bound of the shared counter.
 * @source 0x8014932C @kind data
 */
extern u16 D_8014932C;

/* Shared work-shadow selector byte of the main executable: sub-state 1
 * publishes the value 2 in it.
 * @source 0x80149333 @kind data
 */
extern u8 D_80149333;

/* Shared front-end phase byte of the main executable: the gated arms return
 * while it reads 2 and the action arms latch it to 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared front-end arming byte of the main executable: sub-state 1 sets it to
 * 0x1F.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared content halfword of the main executable: the release lanes require
 * bit 0x02 of it.
 * @source 0x801490A4 @kind data
 */
extern u16 D_801490A4;

/* Shared scenario progress byte of the main executable, read and written by
 * the arms of this handler.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the release lanes clear it.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: sub-state 0 sets it to 1, the
 * advance arm sets it to 2 and the release lanes clear it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: sub-state 1 counts it against
 * 0x14 and the release lanes test it against 0x14 and 0x19 and clear it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the flag arms pass it to
 * the shared flag helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: the release lanes
 * request primary state 0 by clearing it.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared main-RAM byte of the main executable: sub-state 0 mirrors the
 * sub-state value 1 into it.
 * @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Shared front-end action helper of the main executable.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* Shared helper of the main executable called by the arms that seed the
 * selector context and by the release lanes.
 * @source 0x8015C088 @kind function
 */
extern void startFrontendSession(void);

/* Shared front-end record release helper of the main executable.
 * @source 0x8015D404 @kind function
 */
extern void func_8015D404(u32 arg0, s32 arg1);

/* Shared front-end cue queue helper of the main executable.
 * @source 0x80161C20 @kind function
 */
extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape);

/* Shared scenario flag helper of the main executable.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared window opener of the main executable.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end record helper of the main executable.
 * @source 0x801C601C @kind function
 */
extern void func_801C601C(u32 arg0);

/* Shared base-seed publisher of this overlay: sub-states 10 and 11 publish step
 * ids 0x92 and 0x93 through it.
 * @source 0x801FD28C @kind function
 */
extern void publishBaseSeedEnd(u8 step);

/* Shared front selector/context setter of the shared executable, outside this
 * payload.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* @source 0x801FBF30
 * @behavior Nineteen-arm scenario handler over the shared sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x13 before the overlay-local jump table at 0x801F7064 (payload
 * offset 0x464) selects the arm; sub-states 7 through 9 return untouched.
 *
 * Sub-state 0 stores 1 in the shared main-RAM byte D_80146866 (0x80146866),
 * runs startFrontendSession (0x8015C088), advances the sub-state byte to 1, seeds the
 * front selector context through resolveFrontSelection (0x8019FA28) with (0,
 * 0x150000, 0x130000, 0x80) and mirrors the sub-state value 1 into D_80143F1F
 * (0x80143F1F). Sub-state 1 arms the shared arming byte D_8014832E (0x8014832E)
 * to 0x1F, publishes the selector value 2 in D_80149333 (0x80149333) and ramps
 * the shared work-shadow word D_8014932C (0x8014932C) down by 0x80 against the
 * shared counter D_80146867 (0x80146867); at the 0x14 bound it clears
 * D_8014932C and the counter, publishes 2 again, clears scenarioWindowState (0x80146865)
 * and advances to 2.
 *
 * Sub-state 2 returns unless the scenario progress byte g_ScenarioProgress
 * (0x80146864) reads 6; it then runs func_801C601C (0x801C601C) with 0 and
 * advances to 3. Sub-state 3 returns unless g_ScenarioProgress reads 0x13; it
 * then releases the front-end records through func_8015D404 (0x8015D404) with
 * (0, 1) and advances to 4. Sub-state 4 returns unless g_ScenarioProgress reads
 * 0x1E; it then queues the front-end cue activateFrontendSelection (0x80161C20) with (0,
 * 0x64, 8) and advances to 5. Sub-state 5 returns unless g_ScenarioProgress
 * reads 0x28; it then runs startFrontendSession, clears g_ScenarioProgress, stores 2 in
 * D_80146866, advances to 6, sets flag bit 0x3A of the shared flag word
 * D_8014686C (0x8014686C) through setSharedFlagBit (0x8015B580) and seeds the
 * selector context with (0, 0x150000, 0x130000, 0x81). Sub-state 6 returns
 * unless g_ScenarioProgress reads 4; it then clears scenarioWindowState, D_80146866 and
 * D_80146867, runs releaseFrontendOverlay (0x8015C058), releases the sub-state byte and
 * the primary state byte D_80146874 (0x80146874) and sets flag bit 0x3B of
 * D_8014686C through setSharedFlagBit.
 *
 * Sub-state 10 returns unless g_ScenarioProgress reads 0xB; it then publishes
 * base-seed step 0x92 through publishBaseSeedEnd (0x801FD28C), advances to 0xB,
 * stores 0xC in g_ScenarioProgress and opens window 2 through func_801BE1B0
 * (0x801BE1B0). Sub-state 11 returns unless g_ScenarioProgress reads 0xD; it
 * then publishes base-seed step 0x93 through publishBaseSeedEnd, advances to
 * 0xC and stores 0xE in g_ScenarioProgress.
 *
 * Sub-states 12, 15 and 18 hold the release lanes over the shared counter
 * D_80146867 and the shared content halfword D_801490A4 (0x801490A4): when
 * D_80146867 reads 0x14 (unconditionally in sub-state 12, and only while bit
 * 0x02 of D_801490A4 is set in sub-states 15 and 18) they clear scenarioWindowState and
 * D_80146866, clear D_80146867, run releaseFrontendOverlay, clear the sub-state byte and
 * D_80146874 and set flag bit 0x3C of D_8014686C through setSharedFlagBit; when
 * D_80146867 reads 0x19 on those same terms they run the same lane with flag bit
 * 0x3D instead. Sub-states 15 and 18 also clear g_ScenarioProgress on both of
 * their lanes.
 *
 * Sub-state 13 returns while the shared phase byte D_80143BB0 (0x80143BB0) reads
 * 2; otherwise it starts action 0x36 through startFrontendAction (0x80150224), latches
 * D_80143BB0 to 2 and advances to 0xE. Sub-state 14 returns while D_80143BB0
 * reads 2, then advances to 0xF. Sub-state 16 returns while D_80143BB0 reads 2;
 * otherwise it starts action 0x36 through startFrontendAction, latches D_80143BB0 to 2
 * and advances to 0x11. Sub-state 17 returns while D_80143BB0 reads 2, then
 * advances to 0x12.
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the progress-byte address across the
 * arms that re-read it. No byte-identical copy of these 0x558 bytes exists in
 * any of the 396 EMI payloads under `out/binaries/emi` (half span compare), so
 * the clone lever is declined on measurement. The body is written from its
 * original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSeedEndSelector(void) {
  switch (D_80146875) {
  case 0:
    D_80146866 = 1;
    startFrontendSession();
    D_80146875 = 1;
    resolveFrontSelection(0, 0x150000, 0x130000, 0x80);
    D_80143F1F = 1;
    break;
  case 1: {
    u8 *counter = &D_80146867;

    D_8014832E = 0x1F;
    D_80149333 = 2;
    D_8014932C -= 0x80;
    if (++*counter != 0x14) {
      break;
    }
    D_8014932C = 0;
    D_80149333 = 2;
    *counter = 0;
    scenarioWindowState = 0;
    D_80146875 = 2;
    break;
  }
  case 2:
    if (g_ScenarioProgress != 6) {
      break;
    }
    func_801C601C(0);
    D_80146875 = 3;
    break;
  case 3:
    if (g_ScenarioProgress != 0x13) {
      break;
    }
    func_8015D404(0, 1);
    D_80146875 = 4;
    break;
  case 4:
    if (g_ScenarioProgress != 0x1E) {
      break;
    }
    activateFrontendSelection(0, 0x64, 8);
    D_80146875 = 5;
    break;
  case 5: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0x28) {
      break;
    }
    startFrontendSession();
    *progress = 0;
    D_80146866 = 2;
    D_80146875 = 6;
    setSharedFlagBit(D_8014686C, 0x3A);
    resolveFrontSelection(0, 0x150000, 0x130000, 0x81);
    break;
  }
  case 6:
    if (g_ScenarioProgress != 4) {
      break;
    }
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    setSharedFlagBit(D_8014686C, 0x3B);
    break;
  case 10: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0xB) {
      break;
    }
    publishBaseSeedEnd(0x92);
    D_80146875 = 0xB;
    *progress = 0xC;
    func_801BE1B0(2);
    break;
  }
  case 11: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0xD) {
      break;
    }
    publishBaseSeedEnd(0x93);
    D_80146875 = 0xC;
    *progress = 0xE;
    break;
  }
  case 12: {
    u8 *counter = &D_80146867;

    if (*counter == 0x14) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      *counter = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 0x3C);
      break;
    }
    if (*counter == 0x19) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      *counter = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 0x3D);
    }
    break;
  }
  case 13: {
    u8 *phase = &D_80143BB0;

    if (*phase == 2) {
      break;
    }
    startFrontendAction(0x36);
    *phase = 2;
    D_80146875 = 0xE;
    break;
  }
  case 14:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0xF;
    break;
  case 15: {
    u8 *counter = &D_80146867;

    if (*counter == 0x14 && (D_801490A4 & 2) != 0) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      *counter = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 0x3C);
    }
    counter = &D_80146867;
    if (*counter == 0x19 && (D_801490A4 & 2) != 0) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      *counter = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 0x3D);
    }
    break;
  }
  case 16: {
    u8 *phase = &D_80143BB0;

    if (*phase == 2) {
      break;
    }
    startFrontendAction(0x36);
    *phase = 2;
    D_80146875 = 0x11;
    break;
  }
  case 17:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0x12;
    break;
  case 18: {
    u8 *counter = &D_80146867;

    if (*counter == 0x14 && (D_801490A4 & 2) != 0) {
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      *counter = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 0x3C);
    }
    counter = &D_80146867;
    if (*counter == 0x19 && (D_801490A4 & 2) != 0) {
      g_ScenarioProgress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      *counter = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
      setSharedFlagBit(D_8014686C, 0x3D);
    }
    break;
  }
  }
}
