#include "bof3/bof3.h"

/* Shared work-record base of the main executable: arms 18, 19 and 21 publish
 * its address (and the following 0x140-byte record) into the two work-pointer
 * cells below.
 * @source 0x80145E90 @kind data
 */
extern u8 D_80145E90[];

/* Shared work-record pointer cell of the main executable: arms 18, 19 and 21
 * store the work-record base address here.
 * @source 0x80146250 @kind data
 */
extern u8 *D_80146250;

/* Scratchpad work-object pointer cell: arms 18, 19 and 21 store the same
 * work-record address here.
 * @source 0x1F800044 @kind data
 */
extern u8 *workObjectPointer;

/* Shared work-record flag byte of the main executable: arm 18 clears bit 0x40
 * and sets it on the advancing path, arm 21 raises it.
 * @source 0x80145FA8 @kind data
 */
extern u8 D_80145FA8;

/* Shared work-record flag byte of the second record: arm 21 raises bit 0x40 in
 * it.
 * @source 0x801460E8 @kind data
 */
extern u8 D_801460E8;

/* Shared record byte of the main executable: arm 15 uses it as the index of
 * the record field it clears bit 0 in.
 * @source 0x80181B14 @kind data
 */
extern u8 D_80181B14;

/* Shared record field table of the main executable anchored at the byte arm 15
 * clears bit 0 in; the record stride the index scales by is 0xA4.
 * @source 0x8014496F @kind data
 */
extern u8 D_8014496F[];

/* Shared front-end record gate halfword of the main executable: arm 15 returns
 * while it is nonzero.
 * @source 0x80143C40 @kind data
 */
extern u16 D_80143C40;

/* Shared front-end phase byte of the main executable: the gated arms return
 * while it reads 2 and the selector arms latch it to 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared front-end arming byte of the main executable: arms 10 and 15 clear it
 * and arm 11 sets it to 0x1F.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared frame counter halfword of the main executable: arm 21 clears it.
 * @source 0x80146876 @kind data
 */
extern u16 D_80146876;

/* Shared content flag halfword of the main executable: arm 0 returns unless it
 * reads 2.
 * @source 0x801490A8 @kind data
 */
extern u16 D_801490A8;

/* Shared content flag halfword of the main executable: arm 0 requires bit 0x02
 * of it.
 * @source 0x801490A4 @kind data
 */
extern u16 D_801490A4;

/* Shared record-mode halfword of the main executable: arm 19 requires 0xC.
 * @source 0x80145EE8 @kind data
 */
extern u16 D_80145EE8;

/* Shared record-mode byte of the main executable: arm 19 requires 1.
 * @source 0x80145EDA @kind data
 */
extern u8 D_80145EDA;

/* Shared pad-state halfword of the main executable: arm 18 advances once it
 * reads 0x10.
 * @source 0x80145AA8 @kind data
 */
extern u16 GAME_FRONT_PAD_STATE;

/* Shared front-end mode halfword of the main executable: arm 26 toggles mode
 * bit 0x10 of it.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared record argument block of the main executable: arm 0 passes its
 * address to the shared flag test helper.
 * @source 0x80145004 @kind data
 */
extern u8 D_80145004[];

/* Shared scenario progress byte of the main executable, read and written by
 * the gated arms of this handler.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: arm 3 stores 3 in it and arm 18
 * requires 2 before advancing.
 * @source 0x80146865 @kind data
 */
extern u8 D_80146865;

/* Shared main-RAM byte of the main executable: arm 3 stores 3 in it and arm 20
 * tests bit 0x80 of it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: arm 20 tests bit 0x80 of it and
 * the release arms clear it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the flag arms pass it to
 * the shared flag helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: arm 0 requests
 * primary state 6 and the release arms request primary state 0.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared work-shadow selector byte of the main executable: arms 16, 26 and 19
 * return while it reads nonzero.
 * @source 0x80149332 @kind data
 */
extern u8 D_80149332;

/* Scratchpad byte at the base of the shared scratchpad: the record arms store
 * the claimed record index here and reload it before each field store.
 * @source 0x1F800000 @kind data
 */
extern u8 D_1F800000[];

/* Front-end record table of the shared EXE image, anchored at each byte and
 * word field address. The record stride the index scales by is 0x74.
 * @source 0x80143FC8 @kind data
 */
extern u8 recordTable[];

/* @source 0x80143FCD @kind data
 */
extern u8 D_80143FCD[];

/* Shared front-end action helper of the main executable.
 * @source 0x80150224 @kind function
 */
extern void func_80150224(s32 arg0);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void func_8015C058(void);

/* Shared helper of the main executable called by the arms that seed the
 * selector context.
 * @source 0x8015C088 @kind function
 */
extern void func_8015C088(void);

/* Shared front-end mode setter of the main executable.
 * @source 0x8014ECAC @kind function
 */
extern void setFrontLocalMode(u16 arg0);

/* Shared resident sound-cue dispatcher of the main executable.
 * @source 0x8015DF18 @kind function
 */
extern void func_8015DF18(u16 cue);

/* Shared resource helper of the main executable.
 * @source 0x8014D6B8 @kind function
 */
extern void selectActiveWorkSequence(u32 arg0);

/* Shared front-end record release helper of the main executable.
 * @source 0x8015D404 @kind function
 */
extern void func_8015D404(u32 arg0, s32 arg1);

/* Shared front-end cue queue helper of the main executable.
 * @source 0x80161C20 @kind function
 */
extern void func_80161C20(u8 selection_id, s32 cue_level, s32 cue_shape);

/* Shared scenario flag helper of the main executable.
 * @source 0x8015B580 @kind function
 */
extern void func_8015B580(u32 arg0, s32 arg1);

/* Shared flag test helper of the main executable: arm 0 gates the selector on
 * its nonzero answer.
 * @source 0x8015B5D4 @kind function
 */
extern s32 func_8015B5D4(u32 arg0, s32 arg1);

/* Shared window opener of the main executable.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end record helper of the main executable.
 * @source 0x801C601C @kind function
 */
extern void func_801C601C(u32 arg0);

/* Shared field-clear helper of the main executable: arm 15 passes 0 to it.
 * @source 0x801C1E3C @kind function
 */
extern void func_801C1E3C(s32 arg0);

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

/* @source 0x801F9AA0
 * @behavior Twenty-seven-arm scenario handler over the shared sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 0x1B before the overlay-local jump table at 0x801F6D44 (payload
 * offset 0x144) selects the arm; sub-states 4 through 9, 13, 14 and 22 through
 * 24 return untouched.
 *
 * Sub-state 0 returns unless the shared content halfword D_801490A8
 * (0x801490A8) reads 2, bit 0x02 of D_801490A4 (0x801490A4) is set and
 * func_8015B5D4 (0x8015B5D4) answers nonzero for the record argument block
 * D_80145004 (0x80145004) at index 4; it then runs func_8015C088 (0x8015C088),
 * stores 5 in the scenario progress byte g_ScenarioProgress (0x80146864),
 * advances the sub-state byte to 1 and requests primary state 6 by storing 6 in
 * D_80146874 (0x80146874).
 *
 * Sub-state 1 sets flag bit 6 of the shared flag word D_8014686C (0x8014686C)
 * through func_8015B580 (0x8015B580), advances to 2, opens window 2 through
 * func_801BE1B0 (0x801BE1B0) and clears the shared counter D_80146867
 * (0x80146867). Sub-state 2 returns unless g_ScenarioProgress reads 0xC, then
 * releases the front-end records through func_8015D404 (0x8015D404) with (0, 1)
 * and advances to 3. Sub-state 3 returns unless g_ScenarioProgress reads 0x23;
 * it then releases the sub-state byte and the primary state byte, stores 3 in
 * D_80146865 (0x80146865) and D_80146866 (0x80146866), clears g_ScenarioProgress
 * and runs func_8015C058 (0x8015C058).
 *
 * Sub-state 10 returns unless g_ScenarioProgress reads 2; it then queues the
 * front-end cue func_80161C20 (0x80161C20) with (0xA, 0x64, 8), clears the
 * arming byte D_8014832E (0x8014832E), runs func_801C601C (0x801C601C) with 1
 * and advances to 0xB. Sub-state 11 returns unless g_ScenarioProgress reads 3,
 * then arms D_8014832E to 0x1F and advances to 0xC. Sub-state 12 returns unless
 * g_ScenarioProgress reads 0x1A, then advances to 0xF and sets the front-end
 * mode to 4 through setFrontLocalMode (0x8014ECAC).
 *
 * Sub-state 15 returns while the front-end gate halfword D_80143C40
 * (0x80143C40) is nonzero; otherwise it advances to 0x10, stores 4 in
 * D_80146866, clears D_8014832E, clears bit 0 of the record field
 * D_8014496F (0x8014496F) of the row D_80181B14 (0x80181B14) indexes at the
 * 0xA4-byte stride, runs func_801C1E3C (0x801C1E3C) with 0, sets flag bit 5 of
 * D_8014686C through func_8015B580 and seeds the front selector context through
 * resolveFrontSelection (0x8019FA28) with (8, 0x320000, 0x120000, 0x84).
 *
 * Sub-state 16 returns while the shared phase byte D_80143BB0 (0x80143BB0)
 * reads 2 and unless g_ScenarioProgress reads 1; it then stores 2 in
 * g_ScenarioProgress and advances to 0x11. Sub-state 17 returns unless
 * g_ScenarioProgress reads 5; it then queues the cue func_80161C20 with
 * (9, 0x64, 8), claims two front-end records through findFreeRecord (0x8019601C),
 * storing each answer in the scratchpad byte D_1F800000 (0x1F800000) and, when
 * it does not read 0xFF, seeding the record at the 0x74-byte stride scaled by
 * that byte: flag byte 1 at recordTable (0x80143FC8) and byte 0x15 or 0x55 at
 * D_80143FCD (0x80143FCD), then advances to 0x12.
 *
 * Sub-state 18 tests bit 0x80 of D_80146867: when it is set it publishes the
 * work-record base D_80145E90 (0x80145E90) into the shared work-pointer cell
 * D_80146250 (0x80146250) and the scratchpad work pointer at 0x1F800044, clears
 * bit 0x40 of the record flag byte D_80145FA8 (0x80145FA8) and advances to 0x14.
 * Otherwise it returns while D_80146865 reads 2 or the pad-state halfword
 * GAME_FRONT_PAD_STATE (0x80145AA8) does not read 0x10; then it publishes the same work
 * record pointer, raises bit 0x40 of D_80145FA8, dispatches sound cue 0x20F
 * through func_8015DF18 (0x8015DF18), runs selectActiveWorkSequence (0x8014D6B8) with 0x44,
 * stores 1 in D_80146865 and advances to 0x13. Sub-state 19 publishes the same
 * work record pointer, then returns unless D_80145EE8 (0x80145EE8) reads 0xC and
 * D_80145EDA (0x80145EDA) reads 1; otherwise it runs selectActiveWorkSequence with 5 and
 * advances to 0x12. Sub-state 20 tests bit 0x80 of D_80146866: when it is set it
 * stores 6 in g_ScenarioProgress and advances to 0x19, otherwise it stores 7 in
 * g_ScenarioProgress and advances to 0x15.
 *
 * Sub-state 21 returns unless g_ScenarioProgress reads 0x1E; it then stores
 * 0x1F in g_ScenarioProgress, clears D_80146865, D_80146866, D_80146867 and the
 * frame counter halfword D_80146876 (0x80146876), queues the cue func_80161C20
 * with (9, 0x64, 8), claims two front-end records with the 0x15 and 0x55
 * selectors, publishes both the work-record base and the following 0x140-byte
 * record into D_80146250 and the scratchpad work pointer, raises bit 0x40 of
 * D_80145FA8 and of D_801460E8 (0x801460E8), opens window 5 through
 * func_801BE1B0 and advances to 0x12. Sub-state 25 opens window 6 through
 * func_801BE1B0, runs func_801C601C with 2 and advances to 0x1A. Sub-state 26
 * returns unless g_ScenarioProgress reads 0xF and D_80149332 (0x80149332) reads
 * 0; it then toggles mode bit 0x10 of D_80146258 (0x80146258), sets flag bit 7
 * of D_8014686C through func_8015B580, runs func_8015C058 and clears D_80146865,
 * D_80146866, D_80146867, D_80146875, D_80146876 and D_80146874.
 *
 * The function takes no arguments and returns nothing; its 0x20-byte frame
 * keeps $ra, $s1 and $s0, the saved registers holding the 0xFF sentinel and the
 * scratchpad byte address across the record claims. No byte-identical copy of
 * these 0x7A4 bytes exists in any of the 396 EMI payloads under
 * `out/binaries/emi` (half span compare), so the clone lever is declined on
 * measurement. The body is written from its original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runWorkPointerSelector(void) {
  switch (D_80146875) {
  case 0:
    if (D_801490A8 != 2) {
      break;
    }
    if ((D_801490A4 & 2) == 0) {
      break;
    }
    if (func_8015B5D4((u32)D_80145004, 4) == 0) {
      break;
    }
    func_8015C088();
    g_ScenarioProgress = 5;
    D_80146875 = 1;
    D_80146874 = 6;
    break;
  case 1:
    func_8015B580(D_8014686C, 6);
    D_80146875 = 2;
    func_801BE1B0(2);
    D_80146867 = 0;
    break;
  case 2:
    if (g_ScenarioProgress != 0xC) {
      break;
    }
    func_8015D404(0, 1);
    D_80146875 = 3;
    break;
  case 3: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0x23) {
      break;
    }
    D_80146875 = 0;
    D_80146874 = 0;
    D_80146865 = 3;
    D_80146866 = 3;
    *progress = 0;
    func_8015C058();
    break;
  }
  case 10:
    if (g_ScenarioProgress != 2) {
      break;
    }
    func_80161C20(0xA, 0x64, 8);
    D_8014832E = 0;
    func_801C601C(1);
    D_80146875 = 0xB;
    break;
  case 11:
    if (g_ScenarioProgress != 3) {
      break;
    }
    D_8014832E = 0x1F;
    D_80146875 = 0xC;
    break;
  case 12:
    if (g_ScenarioProgress != 0x1A) {
      break;
    }
    D_80146875 = 0xF;
    setFrontLocalMode(4);
    break;
  case 15: {
    u32 offset;

    if (D_80143C40 != 0) {
      break;
    }
    offset = D_80181B14 * 164;
    D_80146875 = 0x10;
    D_80146866 = 4;
    D_8014832E = 0;
    D_8014496F[offset] &= 0xFE;
    func_801C1E3C(0);
    func_8015B580(D_8014686C, 5);
    resolveFrontSelection(8, 0x320000, 0x120000, 0x84);
    break;
  }
  case 16: {
    u8 *progress;

    if (D_80143BB0 == 2) {
      break;
    }
    progress = &g_ScenarioProgress;
    if (*progress != 1) {
      break;
    }
    *progress = 2;
    D_80146875 = 0x11;
    break;
  }
  case 17:
    if (g_ScenarioProgress != 5) {
      break;
    }
    func_80161C20(9, 0x64, 8);
    D_1F800000[0] = findFreeRecord();
    if (D_1F800000[0] != 0xFF) {
      recordTable[D_1F800000[0] * 116] = 1;
      D_80143FCD[D_1F800000[0] * 116] = 0x15;
    }
    D_1F800000[0] = findFreeRecord();
    if (D_1F800000[0] != 0xFF) {
      recordTable[D_1F800000[0] * 116] = 1;
      D_80143FCD[D_1F800000[0] * 116] = 0x55;
    }
    D_80146875 = 0x12;
    break;
  case 18:
    if ((D_80146867 & 0x80) != 0) {
      D_80146250 = D_80145E90;
      workObjectPointer = D_80145E90;
      D_80145FA8 &= 0xBF;
      D_80146875 = 0x14;
      break;
    }
    if (D_80146865 == 2) {
      break;
    }
    if (GAME_FRONT_PAD_STATE != 0x10) {
      break;
    }
    D_80146250 = D_80145E90;
    workObjectPointer = D_80145E90;
    D_80145FA8 |= 0x40;
    func_8015DF18(0x20F);
    selectActiveWorkSequence(0x44);
    D_80146865 = 1;
    D_80146875 = 0x13;
    break;
  case 19:
    D_80146250 = D_80145E90;
    workObjectPointer = D_80145E90;
    if (D_80145EE8 != 0xC) {
      break;
    }
    if (D_80145EDA != 1) {
      break;
    }
    selectActiveWorkSequence(5);
    D_80146875 = 0x12;
    break;
  case 20:
    if ((D_80146866 & 0x80) != 0) {
      g_ScenarioProgress = 6;
      D_80146875 = 0x19;
      break;
    }
    g_ScenarioProgress = 7;
    D_80146875 = 0x15;
    break;
  case 21: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0x1E) {
      break;
    }
    *progress = 0x1F;
    D_80146865 = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146876 = 0;
    func_80161C20(9, 0x64, 8);
    D_1F800000[0] = findFreeRecord();
    if (D_1F800000[0] != 0xFF) {
      recordTable[D_1F800000[0] * 116] = 1;
      D_80143FCD[D_1F800000[0] * 116] = 0x15;
    }
    D_1F800000[0] = findFreeRecord();
    if (D_1F800000[0] != 0xFF) {
      recordTable[D_1F800000[0] * 116] = 1;
      D_80143FCD[D_1F800000[0] * 116] = 0x55;
    }
    D_80146250 = D_80145E90;
    workObjectPointer = D_80145E90;
    D_80146250 = D_80145E90 + 0x140;
    workObjectPointer = D_80145E90 + 0x140;
    D_80145FA8 |= 0x40;
    D_801460E8 |= 0x40;
    func_801BE1B0(5);
    D_80146875 = 0x12;
    break;
  }
  case 25:
    func_801BE1B0(6);
    func_801C601C(2);
    D_80146875 = 0x1A;
    break;
  case 26:
    if (g_ScenarioProgress != 0xF) {
      break;
    }
    if (D_80149332 != 0) {
      break;
    }
    D_80146258 ^= 0x10;
    func_8015B580(D_8014686C, 7);
    func_8015C058();
    D_80146865 = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146876 = 0;
    D_80146874 = 0;
    break;
  }
}
