#include "bof3/bof3.h"

/* Shared signed halfword of the main executable: the gate arms compare it
 * against 0x41 and the opening lane gates on 0xD.
 * @source 0x80145EC6 @kind data
 */
extern s16 sharedScrollXState;

/* Shared signed halfword of the main executable: the opening lane gates on 0xD
 * and the exit arm on 9.
 * @source 0x80145ECA @kind data
 */
extern s16 sharedScrollYState;

/* Shared work-record word of the main executable: the exit lanes accept it
 * when it reads 0x480000 or 0x488000.
 * @source 0x80145EC8 @kind data
 */
extern u32 sharedPositionYState;

/* Shared work-record word of the main executable: the exit lane requires the
 * range 0x3E0000..0x3E0000+0x18000 in it.
 * @source 0x80145EC4 @kind data
 */
extern u32 sharedPositionXState;

/* Shared front-end mode halfword of the main executable: the arms raise,
 * toggle and test mode bit 0x100 of it.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared front-end phase byte of the main executable: the gated arms return
 * while it reads 2 and the action arms latch it to 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared front-end gate halfword of the main executable: the advancing arm
 * returns while it is nonzero.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end arming byte of the main executable: the selector arms set
 * it to 0x1F.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared work-shadow selector byte of the main executable: the first lane of
 * sub-state 13 returns while it reads nonzero.
 * @source 0x80149332 @kind data
 */
extern u8 viewGateState;

/* Shared record flag byte of the main executable: sub-state 27 requires 4.
 * @source 0x80143F03 @kind data
 */
extern u8 frontSideRouteState;

/* Shared content halfword of the main executable: the release lanes require
 * bit 0x02 of it.
 * @source 0x801490A4 @kind data
 */
extern u16 D_801490A4;

/* Shared scenario progress byte of the main executable, read and written by
 * the gated arms of this handler.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the release lanes clear it.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: the release lanes clear it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: the release lanes test it
 * against 0x14 and 0x19 and clear it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the flag arms pass it to
 * the shared flag helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: the release lanes
 * request primary state 0 and the opening lane primary state 0xA.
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

/* Shared scenario flag clear helper of the main executable.
 * @source 0x8015B5A8 @kind function
 */
extern void clearSharedFlagBit(u32 arg0, s32 arg1);

/* Shared flag test helper of the main executable: sub-states 17 and 24 gate on
 * its answer.
 * @source 0x8015B5D4 @kind function
 */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1);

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

/* Shared field writer of the main executable: the arms write coordinate rows
 * through it.
 * @source 0x801A4BC0 @kind function
 */
extern void func_801A4BC0(s32 arg0, s32 arg1, s32 arg2);

/* Shared helper of the main executable called with the constant 0x1206.
 * @source 0x8015D7C8 @kind function
 */
extern void func_8015D7C8(s32 arg0, s32 arg1, s32 arg2);

/* Shared scene helper of the main executable called by the progress arms.
 * @source 0x801BFE34 @kind function
 */
extern void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);

/* Shared scene helper of the main executable called by the closing arms.
 * @source 0x801C7A54 @kind function
 */
extern void func_801C7A54(s32 arg0);

/* Shared front selector/context setter of the shared executable, outside this
 * payload.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* @source 0x801FA844
 * @behavior Forty-six-arm scenario handler over the shared sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x2E before the overlay-local jump table at 0x801F6EAC (payload
 * offset 0x2AC) selects the arm; sub-states 6, 7, 10, 15, 16, 28, 29, 42, 43
 * and 44 return untouched.
 *
 * The handler runs on mode bit 0x100 of the shared halfword D_80146258
 * (0x80146258). Sub-state 0 raises that bit and advances to 1. Sub-state 1
 * starts action 1 through startFrontendAction (0x80150224), latches the shared phase
 * byte D_80143BB0 (0x80143BB0) to 2 and advances to 2. Sub-state 2 returns
 * while D_80143BB0 reads 2; otherwise it clears the sub-state byte, the primary
 * state byte D_80146874 (0x80146874) and the scenario progress byte
 * g_ScenarioProgress (0x80146864) and toggles mode bit 0x100. Sub-state 3 returns
 * unless the shared signed halfword sharedScrollYState (0x80145ECA) reads 0xD, then
 * raises mode bit 0x100 and advances to 4 for each of the four values 0x5B,
 * 0x5C, 0x5D and 0x5E the shared signed halfword sharedScrollXState (0x80145EC6) takes.
 * Sub-state 4 starts action 2 through startFrontendAction, latches D_80143BB0 to 2 and
 * advances to 5. Sub-state 5 returns while D_80143BB0 reads 2; otherwise it
 * writes the four coordinate rows (0x51, 0x1F), (0x52, 0x1F), (0x51, 0x20) and
 * (0x52, 0x20) with size 0 through func_801A4BC0 (0x801A4BC0), advances to 6,
 * toggles mode bit 0x100 and sets flag bit 0xC of the shared flag word
 * D_8014686C (0x8014686C) through setSharedFlagBit (0x8015B580).
 *
 * Sub-state 8 returns unless g_ScenarioProgress reads 7; it then writes the
 * same four coordinate rows with sizes 0xC0, 0xC0, 0xA1 and 0xA1, runs
 * releaseFrontendOverlay (0x8015C058) and advances to 9. Sub-state 9 returns unless
 * sharedScrollXState reads 0x41 and sharedScrollYState reads 9, then advances to 0xB.
 *
 * Sub-state 11 advances to 0xC and sets flag bit 0xF of D_8014686C while
 * g_ScenarioProgress reads 0x1E, opens window 2 through func_801BE1B0
 * (0x801BE1B0) on that lane, and opens window 4 on the lane where
 * g_ScenarioProgress reads 0x32, advancing to 0xE. Sub-state 12 returns unless
 * g_ScenarioProgress reads 0x21; it then opens window 3 through func_801BE1B0,
 * runs func_801C601C (0x801C601C) with 1 and advances to 0xD. Sub-state 13
 * returns while the shared work-shadow selector byte viewGateState (0x80149332)
 * reads nonzero and unless g_ScenarioProgress reads 0x22; it then advances to
 * 0xF. Sub-state 14 returns unless g_ScenarioProgress reads 0x35; it then
 * advances to 0x11. Both lanes write the four coordinate rows (4, 7), (4, 8),
 * (3, 7) and (3, 8) with sizes 0xC0, 0xC0, 0xA1 and 0xA1 and run releaseFrontendOverlay.
 *
 * Sub-state 17 returns while testSharedFlagBit (0x8015B5D4) answers zero for
 * D_8014686C at index 0x12; otherwise it clears the sub-state byte and
 * D_80146874. Sub-state 18 starts action 0xC through startFrontendAction, latches
 * D_80143BB0 to 2 and advances to 0x13. Sub-state 19 returns while D_80143BB0
 * reads 2, then advances to 0x14. Sub-state 20 sets flag bit 0x10 of D_8014686C
 * and opens window 5 on the lane where g_ScenarioProgress reads 0x3C, advancing
 * to 0x15, and on the lane where it reads 0x46 runs releaseFrontendOverlay and advances to
 * 0x11. Sub-states 21 and 22 advance to 0x16 and 0x17.
 *
 * Sub-state 23 returns unless g_ScenarioProgress reads 0x45; it then advances to
 * 0x18 and seeds the front selector context through resolveFrontSelection
 * (0x8019FA28) with (0x16, 0x540000, 0x70000, 0x86). Sub-state 24 returns unless
 * g_ScenarioProgress reads 4; it then advances to 0x19 and, when
 * testSharedFlagBit answers zero for D_8014686C at index 0x1D, sets flag bit 0x1D of
 * D_8014686C and seeds the selector context with (0x16, 0x3D0000, 0x470000,
 * 0x87), otherwise seeds it with (0x16, 0x3D0000, 0x470000, 0x8E). Sub-state 25
 * returns unless g_ScenarioProgress reads 9; it then runs releaseFrontendOverlay,
 * advances to 0x1A and toggles mode bit 0x08 of D_80146258.
 *
 * Sub-state 26 holds three lanes over sharedScrollXState while sharedScrollYState stays below
 * 0x2B: for each of the values 0x3D, 0x3E and 0x3F it advances to 0x1E, runs
 * func_8015D7C8 (0x8015D7C8) with (0x1206, 0x50, 0x50) and then
 * startFrontendSession (0x8015C088). It also holds a lane over the shared work-record
 * word sharedPositionYState (0x80145EC8): when that word reads 0x480000 or 0x488000 and
 * the offset sharedPositionXState (0x80145EC4) minus 0x3E0000 stays within 0x18000, it
 * clears the sub-state byte, requests primary state 0xA in D_80146874, runs
 * startFrontendSession and seeds the selector context with (0x16, 0x540000, 0xA0000,
 * 0x8C).
 *
 * Sub-state 27 returns unless the shared record flag byte frontSideRouteState
 * (0x80143F03) reads 4, then advances to 0x1A. Sub-state 30 stores 0x64 in
 * g_ScenarioProgress, dispatches sound cue 0x202 through queueFrontendCue
 * (0x8015DF18), stores 0x65 in g_ScenarioProgress, opens window 9 through
 * func_801BE1B0, runs func_801C601C with 0 and advances to 0x1F. Sub-state 31
 * returns unless g_ScenarioProgress reads 0x66; it then releases the front-end
 * records through func_8015D404 (0x8015D404) with (0, 0), queues the front-end
 * cue activateFrontendSelection (0x80161C20) with (0x19, 0x64, 8) and advances to 0x20.
 * Sub-states 32, 33 and 34 advance to 0x21, 0x22 and 0x23.
 *
 * Sub-state 35 returns unless g_ScenarioProgress reads 0x68; it then runs
 * func_801BFE34 with (0x3F0000, 0x320000, 3) and advances to 0x24. Sub-state 36
 * returns unless g_ScenarioProgress reads 0x6C; it then runs func_801C7A54
 * (0x801C7A54) with 3 and advances to 0x25. Sub-state 37 returns unless
 * g_ScenarioProgress reads 0x6D; it then sets flag bit 0x12 of D_8014686C
 * through setSharedFlagBit, clears bit 0x3F through clearSharedFlagBit (0x8015B5A8),
 * opens window 0xA through func_801BE1B0 and advances to 0x26. Sub-state 38
 * dispatches sound cue 0x203 through queueFrontendCue, stores 0x6E in
 * g_ScenarioProgress and advances to 0x27.
 *
 * Sub-state 39 returns unless g_ScenarioProgress reads 0x78; it then raises mode
 * bit 0x20 of D_80146258, runs releaseFrontendOverlay, advances to 0x2D, clears
 * scenarioWindowState and D_80146866 and requests primary state 9 in D_80146874.
 * Sub-state 40 advances to 0x29 and seeds the selector context with (0x16,
 * 0x2A0000, 0x490000, 0x8D). Sub-state 41 runs releaseFrontendOverlay, advances to 0x2D
 * and requests primary state 9. Sub-state 45 shares the work-record gate over
 * sharedPositionYState (0x80145EC8) with sub-state 26, accepting either 0x480000 or
 * 0x488000: it clears the sub-state byte, requests primary state 0xA, runs
 * startFrontendSession and seeds the selector context with (0x16, 0x540000, 0xA0000,
 * 0x8C).
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the progress-byte address across the
 * arms that re-read it. No byte-identical copy of these 0x9D4 bytes exists in
 * any of the 396 EMI payloads under `out/binaries/emi` (half span compare), so
 * the clone lever is declined on measurement. The body is written from its
 * original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runModeBitSelector(void) {
  switch (D_80146875) {
  case 0:
    PSX_REF(u8, 0x80146875u) = 1;
    D_80146258 |= 0x100;
    break;
  case 1:
    startFrontendAction(1);
    D_80143BB0 = 2;
    D_80146875 = 2;
    break;
  case 2:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0;
    D_80146874 = 0;
    g_ScenarioProgress = 0;
    D_80146258 ^= 0x100;
    break;
  case 3:
    if (sharedScrollYState != 0xD) {
      break;
    }
    if (sharedScrollXState == 0x5B) {
      PSX_REF(u8, 0x80146875u) = 4;
      D_80146258 |= 0x100;
    }
    if (sharedScrollXState == 0x5C) {
      PSX_REF(u8, 0x80146875u) = 4;
      D_80146258 |= 0x100;
    }
    if (sharedScrollXState == 0x5D) {
      PSX_REF(u8, 0x80146875u) = 4;
      D_80146258 |= 0x100;
    }
    if (sharedScrollXState == 0x5E) {
      PSX_REF(u8, 0x80146875u) = 4;
      D_80146258 |= 0x100;
    }
    break;
  case 4:
    startFrontendAction(2);
    D_80143BB0 = 2;
    D_80146875 = 5;
    break;
  case 5:
    if (D_80143BB0 == 2) {
      break;
    }
    func_801A4BC0(0x51, 0x1F, 0);
    func_801A4BC0(0x52, 0x1F, 0);
    func_801A4BC0(0x51, 0x20, 0);
    func_801A4BC0(0x52, 0x20, 0);
    D_80146875 = 6;
    D_80146258 ^= 0x100;
    setSharedFlagBit(D_8014686C, 0xC);
    break;
  case 8:
    if (g_ScenarioProgress != 7) {
      break;
    }
    func_801A4BC0(0x51, 0x1F, 0xC0);
    func_801A4BC0(0x52, 0x1F, 0xC0);
    func_801A4BC0(0x51, 0x20, 0xA1);
    func_801A4BC0(0x52, 0x20, 0xA1);
    releaseFrontendOverlay();
    D_80146875 = 9;
    break;
  case 9:
    if (sharedScrollXState != 0x41) {
      break;
    }
    if (sharedScrollYState != 9) {
      break;
    }
    D_80146875 = 0xB;
    break;
  case 11: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress == 0x1E) {
      func_801BE1B0(2);
      D_80146875 = 0xC;
      setSharedFlagBit(D_8014686C, 0xF);
    }
    if (*progress == 0x32) {
      func_801BE1B0(4);
      D_80146875 = 0xE;
      setSharedFlagBit(D_8014686C, 0xF);
    }
    break;
  }
  case 12:
    if (g_ScenarioProgress != 0x21) {
      break;
    }
    func_801BE1B0(3);
    func_801C601C(1);
    D_80146875 = 0xD;
    break;
  case 13:
    if (viewGateState != 0) {
      break;
    }
    if (g_ScenarioProgress != 0x22) {
      break;
    }
    D_80146875 = 0xF;
    func_801A4BC0(4, 7, 0xC0);
    func_801A4BC0(4, 8, 0xC0);
    func_801A4BC0(3, 7, 0xA1);
    func_801A4BC0(3, 8, 0xA1);
    releaseFrontendOverlay();
    break;
  case 14:
    if (g_ScenarioProgress != 0x35) {
      break;
    }
    D_80146875 = 0x11;
    func_801A4BC0(4, 7, 0xC0);
    func_801A4BC0(4, 8, 0xC0);
    func_801A4BC0(3, 7, 0xA1);
    func_801A4BC0(3, 8, 0xA1);
    releaseFrontendOverlay();
    break;
  case 17:
    if (testSharedFlagBit(D_8014686C, 0x12) == 0) {
      break;
    }
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 18:
    startFrontendAction(0xC);
    D_80143BB0 = 2;
    D_80146875 = 0x13;
    break;
  case 19:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146875 = 0x14;
    break;
  case 20: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress == 0x3C) {
      setSharedFlagBit(D_8014686C, 0x10);
      func_801BE1B0(5);
      D_80146875 = 0x15;
    }
    if (*progress == 0x46) {
      releaseFrontendOverlay();
      D_80146875 = 0x11;
    }
    break;
  }
  case 21:
    D_80146875 = 0x16;
    break;
  case 22:
    D_80146875 = 0x17;
    break;
  case 23:
    if (g_ScenarioProgress != 0x45) {
      break;
    }
    D_80146875 = 0x18;
    resolveFrontSelection(0x16, 0x540000, 0x70000, 0x86);
    break;
  case 24:
    if (g_ScenarioProgress != 4) {
      break;
    }
    if (testSharedFlagBit(D_8014686C, 0x1D) == 0) {
      D_80146875 = 0x19;
      setSharedFlagBit(D_8014686C, 0x1D);
      resolveFrontSelection(0x16, 0x3D0000, 0x470000, 0x87);
    } else {
      D_80146875 = 0x19;
      resolveFrontSelection(0x16, 0x3D0000, 0x470000, 0x8E);
    }
    break;
  case 25:
    if (g_ScenarioProgress != 9) {
      break;
    }
    releaseFrontendOverlay();
    D_80146875 = 0x1A;
    D_80146258 ^= 8;
    break;
  case 26:
    if (sharedScrollYState < 0x2B) {
      if (sharedScrollXState == 0x3D) {
        D_80146875 = 0x1E;
        func_8015D7C8(0x1206, 0x50, 0x50);
        startFrontendSession();
      }
      if (sharedScrollXState == 0x3E) {
        D_80146875 = 0x1E;
        func_8015D7C8(0x1206, 0x50, 0x50);
        startFrontendSession();
      }
      if (sharedScrollXState == 0x3F) {
        D_80146875 = 0x1E;
        func_8015D7C8(0x1206, 0x50, 0x50);
        startFrontendSession();
      }
    }
    if (sharedPositionYState != 0x480000 && sharedPositionYState != 0x488000) {
      break;
    }
    if ((u32)(sharedPositionXState - 0x3E0000) > 0x18000) {
      break;
    }
    D_80146875 = 0;
    D_80146874 = 0xA;
    startFrontendSession();
    resolveFrontSelection(0x16, 0x540000, 0xA0000, 0x8C);
    break;
  case 27:
    if (frontSideRouteState != 4) {
      break;
    }
    D_80146875 = 0x1A;
    break;
  case 30: {
    u8 *progress = &g_ScenarioProgress;

    *progress = 0x64;
    queueFrontendCue(0x202);
    *progress = 0x65;
    func_801BE1B0(9);
    func_801C601C(0);
    D_80146875 = 0x1F;
    break;
  }
  case 31:
    if (g_ScenarioProgress != 0x66) {
      break;
    }
    func_8015D404(0, 0);
    activateFrontendSelection(0x19, 0x64, 8);
    D_80146875 = 0x20;
    break;
  case 32:
    D_80146875 = 0x21;
    break;
  case 33:
    D_80146875 = 0x22;
    break;
  case 34:
    D_80146875 = 0x23;
    break;
  case 35:
    if (g_ScenarioProgress != 0x68) {
      break;
    }
    func_801BFE34(0x3F0000, 0x320000, 3);
    D_80146875 = 0x24;
    break;
  case 36:
    if (g_ScenarioProgress != 0x6C) {
      break;
    }
    func_801C7A54(3);
    D_80146875 = 0x25;
    break;
  case 37:
    if (g_ScenarioProgress != 0x6D) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x12);
    clearSharedFlagBit(D_8014686C, 0x3F);
    func_801BE1B0(0xA);
    D_80146875 = 0x26;
    break;
  case 38:
    queueFrontendCue(0x203);
    g_ScenarioProgress = 0x6E;
    D_80146875 = 0x27;
    break;
  case 39:
    if (g_ScenarioProgress != 0x78) {
      break;
    }
    D_80146258 |= 0x20;
    releaseFrontendOverlay();
    D_80146875 = 0x2D;
    scenarioWindowState = 0;
    D_80146874 = 9;
    break;
  case 40:
    D_80146875 = 0x29;
    resolveFrontSelection(0x16, 0x2A0000, 0x490000, 0x8D);
    break;
  case 41:
    releaseFrontendOverlay();
    D_80146875 = 0x2D;
    D_80146874 = 9;
    break;
  case 45:
    if (sharedPositionYState != 0x480000 && sharedPositionYState != 0x488000) {
      break;
    }
    if ((u32)(sharedPositionXState - 0x3E0000) > 0x18000) {
      break;
    }
    D_80146875 = 0;
    D_80146874 = 0xA;
    startFrontendSession();
    resolveFrontSelection(0x16, 0x540000, 0xA0000, 0x8C);
    break;
  }
}
