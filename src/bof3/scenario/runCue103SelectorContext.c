#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: the handler starts and
 * re-checks its front-end steps against the value 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared main-RAM byte of the main executable: the closing arm stores the
 * sub-state selector value 0xB here after seeding the selector context.
 * @source 0x80143F1F @kind data
 */
extern u8 D_80143F1F;

/* Party byte (+0x79) of the shared 0x140-byte-stride work records based at
 * 0x80145E90: the first substate chooses between two front-end action ids
 * depending on whether this byte reads 4.
 * @source 0x80145F09 @kind data
 */
extern u8 workRecordField79Table;

/* Shared front-end mode halfword of the main executable: arms 0x1E, 0x80 and
 * 0x08 are set, cleared or toggled by the middle and closing arms.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, cleared, set and read
 * by the arms of this handler.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the release arm clears it and
 * the closing arm sets it to 1.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: the release arm clears it and
 * the closing arm sets it to 2.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scenario flag word of the main executable: the closing arm passes it
 * to the shared flag helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: the release and
 * closing arms request primary state 0.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared front-end action helper of the main executable: it starts the action
 * its argument ids.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared front-end release helper of the main executable.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* Shared helper of the main executable called by the substate that seeds the
 * selector context.
 * @source 0x8015C088 @kind function
 */
extern void startFrontendSession(void);

/* Shared resident front-end sound-cue dispatcher of the main executable.
 * @source 0x8015DF18 @kind function
 */
extern void queueFrontendCue(u16 cue);

/* Shared scenario flag helper of the main executable.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared four-argument helper of the main executable called at the end of the
 * closing arm; its answer is ignored here.
 * @source 0x801650B4 @kind function
 */
extern u8 addGroupedEntryQuantity(u8 arg0, u8 arg1, u8 arg2, u8 arg3);

/* Shared front selector/context setter of the shared executable, outside this
 * payload: it seeds a context with a selection seed, two context words and a
 * kind.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* Shared window opener of the main executable: the first substate opens
 * window 0 when the work-record party byte reads 4.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end record release helper of the main executable: called with
 * 0 by the substate that advances progress to 2.
 * @source 0x801C601C @kind function
 */
extern void func_801C601C(u32 arg0);

/* @source 0x801F9874
 * @behavior Thirteen-arm handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875), read with `lbu` and bounded by an unsigned test
 * against 13 before the overlay-local jump table at 0x801F6D0C (payload offset
 * 0x10C) selects the arm; sub-states 3 through 9 and any out-of-range value
 * return untouched.
 *
 * Sub-state 0 reads the work-record party byte workRecordField79Table (0x80145F09): when it
 * reads 4 it opens window 0 through func_801BE1B0 (0x801BE1B0), starts
 * front-end action 8 through startFrontendAction (0x80150224), latches the shared
 * phase byte D_80143BB0 (0x80143BB0) to 2 and advances the sub-state byte to
 * 2; otherwise it starts action 7 through startFrontendAction, latches D_80143BB0 to
 * 2 and advances the sub-state byte to 1.
 *
 * Sub-state 1 returns while D_80143BB0 still reads 2; otherwise it clears the
 * shared scenario progress byte g_ScenarioProgress (0x80146864), the shared
 * main-RAM bytes scenarioWindowState (0x80146865), D_80146866 (0x80146866) and
 * D_80146867 (0x80146867), runs the shared front-end release helper
 * releaseFrontendOverlay (0x8015C058), clears the sub-state byte and requests primary
 * state 0 by clearing D_80146874 (0x80146874).
 *
 * Sub-state 2 returns while D_80143BB0 still reads 2; otherwise it dispatches
 * sound cue 0x103 through queueFrontendCue (0x8015DF18), raises mode bits 0x1E of
 * the shared halfword D_80146258 (0x80146258) and advances the sub-state byte
 * to 0xA. Sub-state 10 runs startFrontendSession (0x8015C088), advances the sub-state
 * byte to 0xB, seeds the front selector context through resolveFrontSelection
 * (0x8019FA28) with seed 8, context words 0x540000 and 0x1D0000 and kind 0x81,
 * and mirrors the sub-state value 0xB into D_80143F1F (0x80143F1F).
 *
 * Sub-state 11 stores 2 in g_ScenarioProgress, runs func_801C601C
 * (0x801C601C) with 0 and advances the sub-state byte to 0xC. Sub-state 12
 * returns unless g_ScenarioProgress reads 0x16; otherwise it calls the shared
 * flag helper setSharedFlagBit (0x8015B580) with the shared flag word D_8014686C
 * (0x8014686C) and bit 4, stores 1 in scenarioWindowState, clears the sub-state byte
 * and D_80146874, stores 2 in D_80146866, runs releaseFrontendOverlay, toggles mode bit
 * 0x08 and raises mode bit 0x80 of D_80146258, and calls addGroupedEntryQuantity
 * (0x801650B4) with (0, 0x22, 1, 0).
 *
 * The function takes no arguments and returns nothing; its 0x18-byte frame
 * keeps $ra and $s0, the latter holding the sub-state constant 0xB across the
 * selector-context call of sub-state 10. The payload refers to 0x801F9874
 * through exactly one word, the pointer at 0x801FE2BC: no `jal` or `j`
 * immediate targets it, and that word is entry 8 of the contiguous code-pointer
 * run based at 0x801FE29C that the exact dispatcher callProgressTableHandler
 * (0x801F7FC4) indexes with the shared scenario progress byte D_80146872. No
 * byte-identical copy of these 0x22C bytes exists in any of the 396 EMI
 * payloads under `out/binaries/emi`, so the clone lever is declined on
 * measurement. The body is written from its original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runCue103SelectorContext(void) {
  switch (D_80146875) {
  case 0:
    if (workRecordField79Table != 4) {
      startFrontendAction(7);
      D_80143BB0 = 2;
      D_80146875 = 1;
    } else {
      func_801BE1B0(0);
      startFrontendAction(8);
      D_80143BB0 = 2;
      D_80146875 = 2;
    }
    break;
  case 1:
    if (D_80143BB0 == 2) {
      break;
    }
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 2:
    if (D_80143BB0 == 2) {
      break;
    }
    queueFrontendCue(0x103);
    D_80146258 |= 0x1E;
    D_80146875 = 0xA;
    break;
  case 10:
    startFrontendSession();
    D_80146875 = 0xB;
    resolveFrontSelection(8, 0x540000, 0x1D0000, 0x81);
    D_80143F1F = 0xB;
    break;
  case 11:
    g_ScenarioProgress = 2;
    func_801C601C(0);
    D_80146875 = 0xC;
    break;
  case 12:
    if (g_ScenarioProgress != 0x16) {
      break;
    }
    setSharedFlagBit(D_8014686C, 4);
    scenarioWindowState = 1;
    D_80146875 = 0;
    D_80146874 = 0;
    D_80146866 = 2;
    releaseFrontendOverlay();
    D_80146258 = (D_80146258 ^ 8) | 0x80;
    addGroupedEntryQuantity(0, 0x22, 1, 0);
    break;
  }
}
