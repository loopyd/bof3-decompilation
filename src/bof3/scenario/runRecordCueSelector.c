#include "bof3/bof3.h"

/* Shared work-shadow word of the main executable: sub-state 18 counts it down
 * by 0x40 against the 0x2E bound of the shared counter.
 * @source 0x8014932C @kind data
 */
extern u16 D_8014932C;

/* Shared work-shadow selector byte of the main executable: sub-state 18
 * publishes the value 2 in it.
 * @source 0x80149333 @kind data
 */
extern u8 D_80149333;

/* Shared work-shadow selector byte of the main executable: sub-state 19
 * returns while it reads nonzero.
 * @source 0x80149332 @kind data
 */
extern u8 viewGateState;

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

/* Shared front-end mode halfword of the main executable: sub-state 18 raises
 * mode bit 0x08 and sub-state 19 toggles bits 0x08 and 0x60 of it.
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

/* Shared main-RAM byte of the main executable: sub-state 17 clears it and the
 * release arms clear it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: sub-state 18 counts it against
 * 0x2E and the release arms clear it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the flag arms pass it to
 * the shared flag helper.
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
 * word field address. The record stride the index scales by is 0x74.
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
 * the claimed record word at entryOriginXTable.
 * @source 0x801492D8 @kind data
 */
extern s16 D_801492D8;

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

/* Shared front-end mode setter of the main executable.
 * @source 0x8014ECAC @kind function
 */
extern void setFrontLocalMode(u16 arg0);

/* Shared scenario flag helper of the main executable.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared window opener of the main executable.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end record claim helper of the main executable: the record arms
 * store its answer in the scratchpad byte and skip the seeding when it reads
 * 0xFF.
 * @source 0x8019601C @kind function
 */
extern s32 findFreeRecord(void);

/* Shared front selector/context setter of the shared executable, outside this
 * payload.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* @source 0x801FB5BC
 * @behavior Twenty-arm scenario handler over the shared sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x14 before the overlay-local jump table at 0x801F6FE4 (payload
 * offset 0x3E4) selects the arm; sub-states 5 through 9 and 12 through 14
 * return untouched.
 *
 * Sub-state 0 advances the sub-state byte to 1, sets flag bit 0x19 of the
 * shared flag word D_8014686C (0x8014686C) through setSharedFlagBit (0x8015B580)
 * and seeds the front selector context through resolveFrontSelection
 * (0x8019FA28) with (7, 0x20000, 0x140000, 0x80). Sub-state 1 arms the shared
 * front-end arming byte D_8014832E (0x8014832E) to 0x1F and advances to 2.
 *
 * Sub-state 2 returns unless the scenario progress byte g_ScenarioProgress
 * (0x80146864) reads 1; it then claims a front-end record through findFreeRecord
 * (0x8019601C), stores the answer in the scratchpad byte scratchpadTypeFlagsTable
 * (0x1F800000) and, when it does not read 0xFF, seeds the record at the
 * 0x74-byte stride scaled by that byte: flag byte 1 at recordTable (0x80143FC8),
 * byte 0x13 at frontEntryHandlerState (0x80143FCD), the signed halfword D_801492D8
 * (0x801492D8) at entryOriginXTable (0x8014402C), the signed halfword D_801492DA
 * (0x801492DA) at entryOriginYTable (0x80144030), the word 0x31E at entryOriginZTable
 * (0x80144034) and byte 0x14 at frontEntryValueTable (0x80143FD1), then advances to 3.
 * Sub-state 3 returns unless g_ScenarioProgress reads 3 and seeds one record the
 * same way with the word 0x200 in entryOriginZTable before advancing to 4.
 *
 * Sub-state 4 returns unless g_ScenarioProgress reads 0x12; it then sets flag
 * bit 0x1A of D_8014686C through setSharedFlagBit, runs releaseFrontendOverlay (0x8015C058),
 * clears scenarioWindowState (0x80146865), D_80146866 (0x80146866) and D_80146867
 * (0x80146867) and releases the sub-state byte with the primary state byte
 * D_80146874 (0x80146874).
 *
 * Sub-state 10 starts action 0x20 through startFrontendAction (0x80150224), latches
 * the shared phase byte D_80143BB0 (0x80143BB0) to 2 and advances to 0xB.
 * Sub-state 11 returns while D_80143BB0 reads 2; otherwise it runs releaseFrontendOverlay
 * and releases the sub-state byte with the primary state byte. Sub-state 15
 * returns while D_80143BB0 reads 2; otherwise it opens window 1 through
 * func_801BE1B0 (0x801BE1B0) and advances to 0x10. Sub-state 16 returns unless
 * g_ScenarioProgress reads 0x19; it then sets the front-end mode to 0xD through
 * setFrontLocalMode (0x8014ECAC) and advances to 0x11.
 *
 * Sub-state 17 clears D_80146866, advances to 0x12, sets flag bit 0x1B of
 * D_8014686C through setSharedFlagBit and seeds the selector context through
 * resolveFrontSelection with (0xE, 0xF0000, 0x1F0000, 0x80). Sub-state 18 ramps
 * the shared work-shadow word D_8014932C (0x8014932C) down by 0x40 against the
 * shared counter D_80146867, publishes the selector value 2 in D_80149333
 * (0x80149333) on every pass and returns while the counter stays below 0x2E;
 * at the bound it clears D_8014932C, publishes 2 again, clears the counter,
 * stores 2 in g_ScenarioProgress, advances to 0x13 and raises mode bit 0x08 of
 * the shared halfword D_80146258 (0x80146258). Sub-state 19 returns unless
 * g_ScenarioProgress reads 0x19 and the shared work-shadow selector byte
 * viewGateState (0x80149332) reads 0; it then toggles mode bit 0x08 of D_80146258,
 * sets flag bit 0x1C of D_8014686C through setSharedFlagBit, toggles bits 0x08 and
 * 0x60 of D_80146258, runs releaseFrontendOverlay, clears scenarioWindowState, D_80146866 and
 * D_80146867 and releases the sub-state byte with the primary state byte.
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps only $ra. No byte-identical copy of these 0x560 bytes exists in any of
 * the 396 EMI payloads under `out/binaries/emi` (half span compare), so the
 * clone lever is declined on measurement. The body is written from its original
 * bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runRecordCueSelector(void) {
  switch (D_80146875) {
  case 0:
    D_80146875 = 1;
    setSharedFlagBit(D_8014686C, 0x19);
    resolveFrontSelection(7, 0x20000, 0x140000, 0x80);
    break;
  case 1:
    D_8014832E = 0x1F;
    D_80146875 = 2;
    break;
  case 2:
    if (g_ScenarioProgress != 1) {
      break;
    }
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = D_801492D8;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0x31E;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x14;
      D_80146875 = 3;
    }
    break;
  case 3:
    if (g_ScenarioProgress != 3) {
      break;
    }
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = D_801492D8;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0x200;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x14;
      D_80146875 = 4;
    }
    break;
  case 4:
    if (g_ScenarioProgress != 0x12) {
      break;
    }
    setSharedFlagBit(D_8014686C, 0x1A);
    releaseFrontendOverlay();
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 10:
    startFrontendAction(0x20);
    D_80143BB0 = 2;
    D_80146875 = 0xB;
    break;
  case 11:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 15:
    if (D_80143BB0 == 2) {
      break;
    }
    func_801BE1B0(1);
    D_80146875 = 0x10;
    break;
  case 16:
    if (g_ScenarioProgress != 0x19) {
      break;
    }
    setFrontLocalMode(0xD);
    D_80146875 = 0x11;
    break;
  case 17:
    D_80146866 = 0;
    D_80146875 = 0x12;
    setSharedFlagBit(D_8014686C, 0x1B);
    resolveFrontSelection(0xE, 0xF0000, 0x1F0000, 0x80);
    break;
  case 18: {
    u8 *counter = &D_80146867;

    D_80149333 = 2;
    D_8014932C -= 0x40;
    if (++*counter < 0x2E) {
      break;
    }
    D_8014932C = 0;
    D_80149333 = 2;
    *counter = 0;
    g_ScenarioProgress = 2;
    D_80146875 = 0x13;
    D_80146258 |= 8;
    break;
  }
  case 19:
    if (g_ScenarioProgress != 0x19) {
      break;
    }
    if (viewGateState != 0) {
      break;
    }
    D_80146258 ^= 8;
    setSharedFlagBit(D_8014686C, 0x1C);
    D_80146258 ^= 0x60;
    releaseFrontendOverlay();
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  }
}
