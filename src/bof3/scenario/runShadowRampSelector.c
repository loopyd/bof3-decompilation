#include "bof3/bof3.h"

/* Shared work-shadow word of the main executable: arms 1 and 2 ramp it by
 * 0x20 in opposite directions against a 0x50-step counter.
 * @source 0x8014932C @kind data
 */
extern u16 D_8014932C;

/* Shared work-shadow halfword of the main executable: arms 11 and 13 publish
 * the constant 0x20 in it.
 * @source 0x8014932E @kind data
 */
extern u16 viewScaleState;

/* Shared work-shadow selector byte of the main executable: arms 11 and 13
 * publish the value 2 in it.
 * @source 0x80149333 @kind data
 */
extern u8 D_80149333;

/* Shared work-shadow selector byte of the main executable: arms 4, 12 and 14
 * return while it reads nonzero.
 * @source 0x80149332 @kind data
 */
extern u8 viewGateState;

/* Shared work-shadow word of the main executable: arms 11 and 13 store the
 * constants 0x210000 and 0x160000 in it.
 * @source 0x80149308 @kind data
 */
extern u32 renderPairXState;

/* Shared work-shadow word of the main executable: arms 11 and 13 copy the
 * shared word sharedPositionYState into it.
 * @source 0x8014930C @kind data
 */
extern u32 D_8014930C;

/* Shared work-record field word of the main executable: arms 11 and 13 read it
 * and mirror it into D_8014930C.
 * @source 0x80145EC8 @kind data
 */
extern u32 sharedPositionYState;

/* Shared pad-state halfword of the main executable: arm 3 advances once it
 * reads nonzero.
 * @source 0x80145AA8 @kind data
 */
extern u16 GAME_FRONT_PAD_STATE;

/* Shared front-end mode halfword of the main executable: arms 21 and 22 set or
 * toggle mode bit 0x08 of it.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, read and written by
 * the gated arms of this handler.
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

/* Shared main-RAM byte of the main executable: the ramp counter of arms 1 and
 * 2 and the record index arm 20 latches; the release arm clears it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the release arms pass it
 * to the shared flag helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: the release arms
 * request primary state 0 by clearing it.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Scratchpad byte at the base of the shared scratchpad: the record arms store
 * the claimed record index here and reload it before each field store.
 * @source 0x1F800000 @kind data
 */
extern u8 scratchpadTypeFlagsTable[];

/* Front-end record table of the shared EXE image, anchored at each byte and
 * word field address: the address of each byte and word the record arms store
 * carries its own symbol so every store re-forms its address from the scaled
 * record index. The record stride the index scales by is 0x74.
 * @source 0x80143FC8 @kind data
 */
extern u8 recordTable[];

/* @source 0x80143FCD @kind data
 */
extern u8 frontEntryHandlerState[];

/* @source 0x80143FD1 @kind data
 */
extern u8 frontEntryValueTable[];

/* @source 0x8014402C @kind data
 */
extern u8 entryOriginXTable[];

/* @source 0x80144030 @kind data
 */
extern u8 entryOriginYTable[];

/* @source 0x80144034 @kind data
 */
extern u8 entryOriginZTable[];

/* Shared signed halfword of the main executable: the record arms copy it into
 * the claimed record word at entryOriginYTable.
 * @source 0x801492DA @kind data
 */
extern s16 D_801492DA;

/* Shared front-end action helper of the main executable.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* Shared scenario flag helper of the main executable.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared resident front-end sound-cue dispatcher of the main executable.
 * @source 0x8015DF18 @kind function
 */
extern void queueFrontendCue(u16 cue);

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

/* Shared value-row reader of the main executable: arm 3 reads a row back
 * through it.
 * @source 0x801647C4 @kind function
 */
extern void drawCursorMarker(u16 arg0, u16 arg1, s32 arg2);

/* Shared front-end record claim helper of the main executable: the record arms
 * store its answer in the scratchpad byte and skip the seeding when it reads
 * 0xFF.
 * @source 0x8019601C @kind function
 */
extern s32 findFreeRecord(void);

/* @source 0x801F8F34
 * @behavior Twenty-three-arm scenario handler over the shared sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x17 before the overlay-local jump table at 0x801F6CAC (payload
 * offset 0xAC) selects the arm; sub-states 5 through 9 and 15 and 16 return
 * untouched.
 *
 * Sub-state 0 runs func_801C601C (0x801C601C) with 0, opens window 0 through
 * func_801BE1B0 (0x801BE1B0) and advances the sub-state byte to 1. Sub-states 1
 * and 2 ramp the shared work-shadow word D_8014932C (0x8014932C) by 0x20 up and
 * down against the shared counter D_80146867 (0x80146867), publishing the
 * selector value 2 in D_80149333 (0x80149333) on every pass; sub-state 1 stops
 * at the 0x50 bound by storing 0xA00 in D_8014932C and advancing to 2, while
 * sub-state 2 first requires the scenario progress byte g_ScenarioProgress
 * (0x80146864) to read 0x1F and stops at the same bound by clearing D_8014932C
 * and advancing to 3.
 *
 * Sub-state 3 returns unless g_ScenarioProgress reads 0x28; it then reads a
 * value row through drawCursorMarker (0x801647C4) with (0xD2, 0x3C, 0), returns
 * while the shared pad-state halfword GAME_FRONT_PAD_STATE (0x80145AA8) reads 0, and on a
 * nonzero read stores 0x29 in g_ScenarioProgress and advances to 4. Sub-state 4
 * returns unless g_ScenarioProgress reads 0x2A and viewGateState (0x80149332)
 * reads 0, then sets flag bit 2 of the shared flag word D_8014686C (0x8014686C)
 * through setSharedFlagBit (0x8015B580), runs releaseFrontendOverlay (0x8015C058) and
 * releases the sub-state byte, clearing it together with the primary state byte
 * D_80146874 (0x80146874).
 *
 * Sub-state 10 opens window 1 through func_801BE1B0 and runs func_801C601C
 * with 5 before advancing to 0xB. Sub-state 11 returns unless g_ScenarioProgress
 * reads 1; it then stores 0x210000 in the shared work-shadow word renderPairXState
 * (0x80149308), stores 0x20 in the halfword viewScaleState (0x8014932E), copies the
 * shared word sharedPositionYState (0x80145EC8) into D_8014930C (0x8014930C) and advances
 * to 0xC. Sub-state 12 returns while viewGateState reads nonzero, otherwise stores
 * 2 in g_ScenarioProgress and advances to 0xD. Sub-state 13 returns unless
 * g_ScenarioProgress reads 3; it then repeats the 0x160000 / 0x20 / sharedPositionYState
 * publish of sub-state 11, claims a front-end record through findFreeRecord
 * (0x8019601C), stores the answer in the scratchpad byte scratchpadTypeFlagsTable
 * (0x1F800000) and, when it does not read 0xFF, seeds the record at the
 * 0x74-byte stride scaled by that byte: flag byte 1 at recordTable (0x80143FC8),
 * byte 0x13 at frontEntryHandlerState (0x80143FCD), the word -0x1CE at entryOriginXTable
 * (0x8014402C), the signed halfword D_801492DA (0x801492DA) at entryOriginYTable
 * (0x80144030), the word 0x26E at entryOriginZTable (0x80144034) and byte 0x14 at
 * frontEntryValueTable (0x80143FD1), then advances to 0xE. Sub-state 14 returns while
 * viewGateState reads nonzero, otherwise stores 4 in g_ScenarioProgress and advances
 * to 0x11.
 *
 * Sub-state 17 returns unless g_ScenarioProgress reads 0xA; it then queues the
 * front-end cue activateFrontendSelection (0x80161C20) with (0x14, 0x64, 8) and advances to
 * 0x12. Sub-state 18 returns unless g_ScenarioProgress reads 0xB; it then claims
 * and seeds one record with the -0x2AA and 0x200 words and advances to 0x13.
 * Sub-state 19 returns unless g_ScenarioProgress reads 0x10; it then claims and
 * seeds one record with the -0x35A and 0x200 words and advances to 0x14.
 * Sub-state 20 returns unless g_ScenarioProgress reads 0x18; it then releases
 * the front-end records through func_8015D404 (0x8015D404) with (0, 1), queues
 * the cue activateFrontendSelection with (0x13, 0x64, 8), claims and seeds one record with
 * the -0x2AA and 0x200 words, stores the claimed record index in D_80146867 and
 * advances to 0x15.
 *
 * Sub-state 21 returns while the record flag byte recordTable of the row
 * D_80146867 indexes at the 0x74-byte stride reads nonzero; otherwise it clears
 * D_80146867, stores 0x19 in g_ScenarioProgress, advances to 0x16 and raises the
 * mode bit 0x08 of the shared halfword D_80146258 (0x80146258). Sub-state 22
 * returns unless g_ScenarioProgress reads 0x22, then sets flag bit 3 of
 * D_8014686C through setSharedFlagBit, toggles mode bit 0x08 of D_80146258, runs
 * releaseFrontendOverlay, clears scenarioWindowState, D_80146866 and D_80146867 and releases the
 * sub-state byte with the primary state byte.
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the value D_80146867 indexes while the
 * arm-3 row read and the record arms run. No byte-identical copy of these 0x938
 * bytes exists in any of the 396 EMI payloads under `out/binaries/emi` (half
 * span compare), so the clone lever is declined on measurement. The body is
 * written from its original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runShadowRampSelector(void) {
  switch (D_80146875) {
  case 0:
    func_801C601C(0);
    func_801BE1B0(0);
    D_80146875 = 1;
    break;
  case 1: {
    u8 *counter = &D_80146867;

    D_80149333 = 2;
    D_8014932C += 0x20;
    if (++*counter < 0x50) {
      break;
    }
    D_8014932C = 0xA00;
    D_80149333 = 2;
    *counter = 0;
    D_80146875 = 2;
    break;
  }
  case 2:
    if (g_ScenarioProgress != 0x1F) {
      break;
    }
    D_80149333 = 2;
    D_8014932C -= 0x20;
    if (++D_80146867 < 0x50) {
      break;
    }
    D_8014932C = 0;
    D_80149333 = 2;
    D_80146867 = 0;
    D_80146875 = 3;
    break;
  case 3: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0x28) {
      break;
    }
    drawCursorMarker(0xD2, 0x3C, 0);
    if (GAME_FRONT_PAD_STATE == 0) {
      break;
    }
    *progress = 0x29;
    D_80146875 = 4;
    break;
  }
  case 4:
    if (g_ScenarioProgress != 0x2A) {
      break;
    }
    if (viewGateState != 0) {
      break;
    }
    setSharedFlagBit(D_8014686C, 2);
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 10:
    func_801BE1B0(1);
    func_801C601C(5);
    D_80146875 = 0xB;
    break;
  case 11:
    if (g_ScenarioProgress != 1) {
      break;
    }
    renderPairXState = 0x210000;
    viewScaleState = 0x20;
    D_80146875 = 0xC;
    D_8014930C = sharedPositionYState;
    break;
  case 12:
    if (viewGateState != 0) {
      break;
    }
    g_ScenarioProgress = 2;
    D_80146875 = 0xD;
    break;
  case 13:
    if (g_ScenarioProgress != 3) {
      break;
    }
    renderPairXState = 0x160000;
    viewScaleState = 0x20;
    D_8014930C = sharedPositionYState;
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = -0x1CE;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0x26E;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x14;
      D_80146875 = 0xE;
    }
    break;
  case 14:
    if (viewGateState != 0) {
      break;
    }
    g_ScenarioProgress = 4;
    D_80146875 = 0x11;
    break;
  case 17:
    if (g_ScenarioProgress != 0xA) {
      break;
    }
    activateFrontendSelection(0x14, 0x64, 8);
    D_80146875 = 0x12;
    break;
  case 18:
    if (g_ScenarioProgress != 0xB) {
      break;
    }
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = -0x2AA;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0x200;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x14;
      D_80146875 = 0x13;
    }
    break;
  case 19:
    if (g_ScenarioProgress != 0x10) {
      break;
    }
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = -0x35A;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0x200;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x14;
      D_80146875 = 0x14;
    }
    break;
  case 20:
    if (g_ScenarioProgress != 0x18) {
      break;
    }
    func_8015D404(0, 1);
    activateFrontendSelection(0x13, 0x64, 8);
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = -0x2AA;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0x200;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x14;
      D_80146875 = 0x15;
      D_80146867 = scratchpadTypeFlagsTable[0];
    }
    break;
  case 21: {
    u8 *counter = &D_80146867;

    if (recordTable[*counter * 116] != 0) {
      break;
    }
    *counter = 0;
    g_ScenarioProgress = 0x19;
    D_80146875 = 0x16;
    D_80146258 |= 8;
    break;
  }
  case 22:
    if (g_ScenarioProgress != 0x22) {
      break;
    }
    setSharedFlagBit(D_8014686C, 3);
    D_80146258 ^= 8;
    releaseFrontendOverlay();
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  }
}
