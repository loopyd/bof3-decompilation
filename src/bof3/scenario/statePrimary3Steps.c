#include "bof3/bof3.h"

/* Shared scenario progress byte every progress-gated arm of this body waits on,
 * one arm clears and one arm increments.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared primary state byte of the front-end state tuple, cleared by the reset
 * tail.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared secondary sub-state byte of the same tuple and the switch operand of
 * this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared tick halfword the decrement arm ticks down once per frame.
 * @source 0x80146876 @kind data
 */
extern u16 frontStepCountdownState;

/* Shared flag-bank word the seeding arms hand to the bit helper.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared front-end phase byte the action arms publish 2 in and the next arm
 * waits on to leave 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared gate halfword the entry arms return while it reads nonzero.
 * @source 0x80143C40 @kind data
 */
extern u16 frontModeGateState;

/* Shared selector bytes the two seeding arms publish 0xFF and 4 in.
 * @source 0x80143F1D @kind data
 */
extern u8 frontRequestKindState;
/* @source 0x80143F1E @kind data
 */
extern u8 pendingEntryModeState;

/* Shared front-end step byte the arms that start a step publish 0 and 0x1F in.
 * @source 0x8014832E @kind data
 */
extern u8 D_8014832E;

/* Shared index byte that selects the 0xA4-byte row the 9 arm marks.
 * @source 0x80181B18 @kind data
 */
extern u8 D_80181B18;

/* Byte 6 of the same 0xA4-byte-stride row, cleared by the 9 arm.
 * @source 0x80144982 @kind table
 */
extern u8 D_80144982[];

/* Shared status halfword whose bit 3 the reset tail clears.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void startFrontendAction(s32 action_id);
void func_801BE1B0(u32 arg0);
void setFrontLocalMode(u16 arg0);
void startFrontendSession(void); /* @source 0x8015C088 */
void func_801C16B8(void);
void yieldCallbackSlotScheduler(u16 countdown); /* @source 0x8014B87C @kind function */

/* @source 0x801F88DC
 * @behavior Primary-state handler of this scenario overlay and entry 3 of the
 *           ten-word handler table at 0x801FC424 that callPrimaryStateHandler4
 *           indexes with the shared primary state byte D_80146874, so a primary
 *           state reading 3 runs it; the table word at 0x801FC430 is its only
 *           image word and no in-image jal names 0x801F88DC. It steps the
 *           shared secondary sub-state byte D_80146875 through this overlay's
 *           front-end entry chain, selecting the arm from the 13-slot jump table
 *           the payload keeps at 0x801F6D04; the byte is read with lbu, the
 *           bound test is `sltiu` against 0xD and the state byte and its bound
 *           test are hoisted above the frame setup. Sub-state 0, once the
 *           progress byte reads 2, requests the selector context
 *           resolveFrontSelection(0x96, 0x3C8000, 0x378000, 0x81) and advances
 *           to 1. Sub-state 1, at progress 8, sets flag 0xA of the bank
 *           D_8014686C through setSharedFlagBit, requests
 *           resolveFrontSelection(0x96, 0x158000, 0x230000, 3), publishes 0xFF
 *           in frontRequestKindState and 4 in pendingEntryModeState and advances to 2. Sub-state 2
 *           advances to 3 once the gate halfword frontModeGateState is clear. Sub-state
 *           3 ticks frontStepCountdownState down and, at zero, runs setFrontLocalMode(1),
 *           publishes 0x1F in D_8014832E and 4 in D_80146875 and increments the
 *           progress byte. Sub-state 4, at progress 0xA, requests
 *           resolveFrontSelection(0x96, 0x3C8000, 0xD0000, 0x83) and advances to
 *           5. Sub-state 5, at progress 0x18, sets flag 0xB through
 *           setSharedFlagBit, requests resolveFrontSelection(0x96, 0x1A0000,
 *           0x190000, 0x84) and advances to 6. Sub-state 6, at progress 0x1B,
 *           requests resolveFrontSelection(0x96, 0x3B0000, 0x368000, 0x85) and
 *           advances to 7. Sub-state 7, at progress 0x24, runs setFrontLocalMode(0)
 *           and advances to 8. Sub-state 8, once the gate halfword is clear,
 *           publishes 0 in D_8014832E, starts action 0x15 through
 *           startFrontendAction, publishes phase 2 in D_80143BB0 and advances to 9.
 *           Sub-state 9 returns while D_80143BB0 still reads 2; otherwise it
 *           clears the byte-6 column of the 0xA4-byte row D_80181B18 selects in
 *           D_80144982, runs func_801C16B8 and yieldCallbackSlotScheduler(1),
 *           publishes 6 in D_80143BB0 and advances to 0xA. Sub-state 0xA, once
 *           D_80143BB0 is clear, runs startFrontendSession, clears the progress byte,
 *           sets flag 0xC through setSharedFlagBit, requests
 *           resolveFrontSelection(0x96, 0x3C0000, 0x390000, 1), publishes 0xFF
 *           in frontRequestKindState and pendingEntryModeState and advances to 0xB. Sub-state 0xB,
 *           once D_80143BB0 is clear, publishes 0x1F in D_8014832E, runs
 *           setFrontLocalMode(1) and advances to 0xC. Sub-state 0xC, once the gate
 *           halfword is clear, clears bit 3 of D_80146258, runs releaseFrontendOverlay
 *           and clears the primary and secondary state bytes. The body takes no
 *           arguments and returns nothing; its 0x18-byte frame keeps $ra at
 *           0x14 and $s0 at 0x10 for the D_80143BB0 pointer the 9 arm holds
 *           across its two calls. The jump table is placed by this target's
 *           matching section-placement row for the .rodata section at
 *           0x801F6D04.
 *
 * Name evidence: the body is entry 3 of the reviewed primary-state handler table
 * at 0x801FC424, whose word 0x801FC430 holds 0x801F88DC, so a primary state
 * reading 3 runs it; it switches on the shared secondary sub-state byte
 * D_80146875 exactly as the other handlers of this overlay do and dispatches
 * through the 13-slot jump table at 0x801F6D04. This target's accepted
 * primary-state handlers carry the family spelling statePrimary<N>Steps keyed by
 * that table index (statePrimary1Steps through statePrimary7Steps), so entry 3
 * is statePrimary3Steps.
 *
 * Levers: the data lever is declined because the range opens with the
 * `lui`/`lbu` of D_80146875 and the `addiu $sp, $sp, -0x18` prologue, ends with
 * `jr $ra` and holds its own jump-table dispatch and return path; the carve
 * lever is declined because the span is the complete declared row from
 * 0x801F88DC to the next declared entry 0x801F8CE4; the clone lever is declined
 * because a scan of all extracted payloads under out/binaries finds no copy of
 * this 0x408-byte span - the only hit is this target's own payload at file
 * offset 0x1CDC - since the span names this payload's own jump table at
 * 0x801F6D04.
 *
 * Shape: statement order, operand forms and declaration style follow the three
 * exact in-target switch bodies statePrimary2Steps, statePrimary4Steps and
 * statePrimary6Steps. Every literal, call constant and bound here is this span's
 * own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary3Steps(void) {
  switch (D_80146875) {
  case 0:
    if (g_ScenarioProgress != 2) {
      return;
    }
    resolveFrontSelection(0x96, 0x3C8000, 0x378000, 0x81);
    D_80146875 = 1;
    return;
  case 1:
    if (g_ScenarioProgress != 8) {
      return;
    }
    setSharedFlagBit(D_8014686C, 0xA);
    resolveFrontSelection(0x96, 0x158000, 0x230000, 3);
    frontRequestKindState = 0xFF;
    pendingEntryModeState = 4;
    D_80146875 = 2;
    return;
  case 2:
    if (frontModeGateState != 0) {
      return;
    }
    D_80146875 = 3;
    return;
  case 3: {
    u16* counter = &frontStepCountdownState;
    u8* progress;

    *counter = *counter - 1;
    if (*counter == 0) {
      setFrontLocalMode(1);
      D_8014832E = 0x1F;
      progress = &g_ScenarioProgress;
      D_80146875 = 4;
      (*progress)++;
    }
    return;
  }
  case 4:
    if (g_ScenarioProgress != 0xA) {
      return;
    }
    resolveFrontSelection(0x96, 0x3C8000, 0xD0000, 0x83);
    D_80146875 = 5;
    return;
  case 5:
    if (g_ScenarioProgress != 0x18) {
      return;
    }
    setSharedFlagBit(D_8014686C, 0xB);
    resolveFrontSelection(0x96, 0x1A0000, 0x190000, 0x84);
    D_80146875 = 6;
    return;
  case 6:
    if (g_ScenarioProgress != 0x1B) {
      return;
    }
    resolveFrontSelection(0x96, 0x3B0000, 0x368000, 0x85);
    D_80146875 = 7;
    return;
  case 7:
    if (g_ScenarioProgress != 0x24) {
      return;
    }
    setFrontLocalMode(0);
    D_80146875 = 8;
    return;
  case 8:
    if (frontModeGateState != 0) {
      return;
    }
    D_8014832E = 0;
    startFrontendAction(0x15);
    D_80143BB0 = 2;
    D_80146875 = 9;
    return;
  case 9: {
    u8* phase = &D_80143BB0;

    if (*phase == 2) {
      return;
    }
    D_80144982[(u32)D_80181B18 * 0xA4u] = 0;
    func_801C16B8();
    yieldCallbackSlotScheduler(1);
    *phase = 6;
    D_80146875 = 0xA;
    return;
  }
  case 10:
    if (D_80143BB0 != 0) {
      return;
    }
    startFrontendSession();
    g_ScenarioProgress = 0;
    setSharedFlagBit(D_8014686C, 0xC);
    resolveFrontSelection(0x96, 0x3C0000, 0x390000, 1);
    frontRequestKindState = 0xFF;
    pendingEntryModeState = 0xFF;
    D_80146875 = 0xB;
    return;
  case 11:
    if (D_80143BB0 != 0) {
      return;
    }
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    D_80146875 = 0xC;
    return;
  case 12:
    if (frontModeGateState != 0) {
      return;
    }
    D_80146258 &= 0xFFF7;
    releaseFrontendOverlay();
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  }
}
