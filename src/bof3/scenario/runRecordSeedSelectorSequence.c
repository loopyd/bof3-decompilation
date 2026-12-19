#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: the handler latches it
 * to 2 and its gated substate returns while it reads 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared header gate halfword of the main executable: two substates run only
 * while it reads 0.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared front-end mode halfword of the main executable: the opening arm
 * toggles mode bit 0x20.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, read and written by
 * the gated substates.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: cleared by the closing arm.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: set by the selector arms and
 * cleared by the closing arm.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: cleared by the closing arm.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: passed to the flag setter
 * and the selector-context seed.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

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

/* Shared effect bank byte of the main executable: the closing arm clears it
 * and the header-gated arm arms it to 0x1F.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared main-RAM byte of the main executable: the selector arm mirrors the
 * sub-state value 0xFF here after seeding the context.
 * @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Scratchpad byte at the base of the shared scratchpad: the record arm stores
 * the claimed record index here and reloads it before each field store.
 * @source 0x1F800000 @kind data
 */
extern u8 scratchpadTypeFlagsTable[];

/* Front-end record table of the shared EXE image, anchored at each byte and
 * word field address: the address of each byte and word the record arm stores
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

/* Shared signed halfword of the main executable: the record arm copies it into
 * the claimed record word at entryOriginXTable.
 * @source 0x801492D8 @kind data
 */
extern s16 D_801492D8;

/* Shared signed halfword of the main executable: the record arm copies it into
 * the claimed record word at entryOriginYTable.
 * @source 0x801492DA @kind data
 */
extern s16 D_801492DA;

/* Shared front-end mode helper of the main executable.
 * @source 0x8014ECAC @kind function
 */
extern void setFrontLocalMode(u16 arg0);

/* Shared front-end action helper of the main executable.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared scenario flag setter of the main executable.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared two-argument helper of the main executable whose answer gates the
 * substate that advances to 6.
 * @source 0x8015BBA4 @kind function
 */
extern s32 func_8015BBA4(s32 arg0, s32 arg1);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* Shared front-end cue queue helper of the main executable.
 * @source 0x80161C20 @kind function
 */
extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape);

/* Shared front-end record claim helper of the main executable: it returns the
 * claimed record index, 0xFF when the table is full.
 * @source 0x8019601C @kind function
 */
extern s32 findFreeRecord(void);

/* Shared front selector/context setter of the shared executable, outside this
 * payload.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* Shared helper of the main executable called by the closing arm.
 * @source 0x801C16B8 @kind function
 */
extern void func_801C16B8(void);

/* Shared front-end record release helper of the main executable.
 * @source 0x801C601C @kind function
 */
extern void func_801C601C(u32 arg0);

/* @source 0x801FBB1C
 * @behavior Eleven-arm handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0xB before the overlay-local jump table at 0x801F7034 (payload offset
 * 0x434) selects the arm; any out-of-range value returns untouched.
 *
 * Sub-state 0 stores 1 in D_80146866 (0x80146866) and advances the sub-state
 * byte to 1, toggles mode bit 0x20 of the shared halfword D_80146258
 * (0x80146258), seeds the front selector context through resolveFrontSelection
 * (0x8019FA28) with seed 5, context words 0x300000 and 0x10000 and kind 0, and
 * stores 0xFF in D_80143F1F (0x80143F1F). Sub-state 1 stores 1 in the shared
 * scenario progress byte g_ScenarioProgress (0x80146864), runs func_801C601C
 * (0x801C601C) with 0 and advances the sub-state byte to 2.
 *
 * Sub-state 2 returns unless g_ScenarioProgress reads 2; otherwise it sets
 * front-end mode 0xE through setFrontLocalMode (0x8014ECAC), arms the shared effect
 * bank byte D_8014832E (0x8014832E) to 0x1F and advances the sub-state byte to
 * 3. Sub-state 3 returns while the shared header gate halfword frontModeGateState
 * (0x80143C40) reads nonzero; otherwise it queues front-end cue activateFrontendSelection
 * (0x80161C20) with selection id 8, level 0x64 and shape 8 and advances the
 * sub-state byte to 4.
 *
 * Sub-state 4 returns unless g_ScenarioProgress reads 5. Otherwise it claims a
 * front-end record by storing the answer of findFreeRecord (0x8019601C) in the
 * scratchpad byte at 0x1F800000 and, when that byte is not 0xFF, seeds the
 * record at the 0x74-byte stride scaled by that byte: the record flag byte
 * recordTable (0x80143FC8) takes 1, the byte frontEntryHandlerState (0x80143FCD) takes
 * 0x13, the word at entryOriginXTable (0x8014402C) takes the signed halfword
 * D_801492D8 (0x801492D8), the word at entryOriginYTable (0x80144030) takes the
 * signed halfword D_801492DA (0x801492DA), the word at entryOriginZTable (0x80144034)
 * takes 0xE3 and the byte frontEntryValueTable (0x80143FD1) takes 0x40. It then advances
 * the sub-state byte to 5.
 *
 * Sub-state 5 returns unless g_ScenarioProgress reads 6, calls func_8015BBA4
 * (0x8015BBA4) with (-0x50, -2) and advances the sub-state byte to 6 only when
 * its answer is 0. Sub-state 6 returns unless g_ScenarioProgress reads 8, sets
 * front-end mode 0xD through setFrontLocalMode and advances the sub-state byte to
 * 7. Sub-state 7 returns while frontModeGateState reads nonzero; otherwise it clears
 * D_8014832E, stores 9 in g_ScenarioProgress, starts front-end action 4 through
 * startFrontendAction (0x80150224), latches the shared phase byte D_80143BB0
 * (0x80143BB0) to 2 and advances the sub-state byte to 8.
 *
 * Sub-state 8 returns while D_80143BB0 reads 2; otherwise it stores 2 in
 * D_80146866, advances the sub-state byte to 9, sets flag bit 0x15 of the
 * shared flag word D_8014686C (0x8014686C) through setSharedFlagBit (0x8015B580)
 * and seeds resolveFrontSelection with seed 5, context words 0x540000 and
 * 0x250000 and kind 0x81. Sub-state 9 returns unless g_ScenarioProgress reads
 * 0x14; otherwise it stores 3 in D_80146866, advances the sub-state byte to
 * 0xA, sets flag bit 0x16 of D_8014686C through setSharedFlagBit and seeds
 * resolveFrontSelection with seed 5, context words 0x100000 and 0xD0000 and
 * kind 0x82.
 *
 * Sub-state 0xA runs the front-end release helper releaseFrontendOverlay (0x8015C058)
 * and func_801C16B8 (0x801C16B8), then clears g_ScenarioProgress, scenarioWindowState
 * (0x80146865), D_80146866, D_80146867 (0x80146867), the sub-state byte and
 * the shared primary state byte D_80146874 (0x80146874).
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps only $ra at 0x10, and the record arm reloads the claimed index from its
 * scratchpad byte before each field store. The payload refers to 0x801FBB1C
 * through exactly one word, the pointer at 0x801FE2D8: no `jal` or `j`
 * immediate targets it, and that word is entry 15 of the contiguous code-pointer
 * run based at 0x801FE29C that the exact dispatcher callProgressTableHandler
 * (0x801F7FC4) indexes with the shared scenario progress byte D_80146872. No
 * byte-identical copy of these 0x414 bytes exists in any of the 396 EMI
 * payloads under `out/binaries/emi`, so the clone lever is declined on
 * measurement. The body is written from its original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runRecordSeedSelectorSequence(void) {
  switch (D_80146875) {
  case 0:
    D_80146866 = 1;
    D_80146875 = 1;
    D_80146258 ^= 0x20;
    resolveFrontSelection(5, 0x300000, 0x10000, 0);
    D_80143F1F = 0xFF;
    break;
  case 1:
    g_ScenarioProgress = 1;
    func_801C601C(0);
    D_80146875 = 2;
    break;
  case 2:
    if (g_ScenarioProgress != 2) {
      break;
    }
    setFrontLocalMode(0xE);
    D_8014832E = 0x1F;
    D_80146875 = 3;
    break;
  case 3:
    if (frontModeGateState != 0) {
      break;
    }
    activateFrontendSelection(8, 0x64, 8);
    D_80146875 = 4;
    break;
  case 4: {
    if (g_ScenarioProgress != 5) {
      break;
    }
    scratchpadTypeFlagsTable[0] = findFreeRecord();
    if (scratchpadTypeFlagsTable[0] != 0xFF) {
      recordTable[scratchpadTypeFlagsTable[0] * 116] = 1;
      frontEntryHandlerState[scratchpadTypeFlagsTable[0] * 116] = 0x13;
      *(s32 *)(entryOriginXTable + scratchpadTypeFlagsTable[0] * 116) = D_801492D8;
      *(s32 *)(entryOriginYTable + scratchpadTypeFlagsTable[0] * 116) = D_801492DA;
      *(s32 *)(entryOriginZTable + scratchpadTypeFlagsTable[0] * 116) = 0xE3;
      frontEntryValueTable[scratchpadTypeFlagsTable[0] * 116] = 0x40;
      D_80146875 = 5;
    }
    break;
  }
  case 5:
    if (g_ScenarioProgress != 6) {
      break;
    }
    if (func_8015BBA4(-0x50, -2) == 0) {
      D_80146875 = 6;
    }
    break;
  case 6:
    if (g_ScenarioProgress != 8) {
      break;
    }
    setFrontLocalMode(0xD);
    D_80146875 = 7;
    break;
  case 7:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    g_ScenarioProgress = 9;
    startFrontendAction(4);
    D_80143BB0 = 2;
    D_80146875 = 8;
    break;
  case 8:
    if (D_80143BB0 == 2) {
      break;
    }
    D_80146866 = 2;
    D_80146875 = 9;
    setSharedFlagBit(D_8014686C, 0x15);
    resolveFrontSelection(5, 0x540000, 0x250000, 0x81);
    break;
  case 9:
    if (g_ScenarioProgress != 0x14) {
      break;
    }
    D_80146866 = 3;
    D_80146875 = 0xA;
    setSharedFlagBit(D_8014686C, 0x16);
    resolveFrontSelection(5, 0x100000, 0xD0000, 0x82);
    break;
  case 0xA:
    releaseFrontendOverlay();
    func_801C16B8();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  }
}
