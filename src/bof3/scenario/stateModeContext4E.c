#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80144A13 @kind data */
extern u8 D_80144A13;
/* @source 0x80144CA3 @kind data */
extern u8 D_80144CA3;
/* @source 0x80144D47 @kind data */
extern u8 D_80144D47;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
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

void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
void publishWorkBaseFront(u8 arg0);

/* @source 0x801FC380
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over seven values through the overlay-local jump table at
 * 0x801F73DC (payload offset 0x7DC). Sub-state 0 runs
 * publishWorkBaseFront(0x91) and advances to 1. Sub-state 1 advances directly to
 * 2 and then dispatches D_80145024 & 0x7F: mode 1 requests
 * resolveFrontSelection(0x4E, 0x250000, 0xAE0000, 0x8A) and mode 2 requests
 * resolveFrontSelection(0x4E, 0x250000, 0xAE0000, 0x89), every other mode leaving the
 * state untouched. Sub-state 2, once g_ScenarioProgress reads 1, advances to 3,
 * sets bit 0x30 of the shared flag word D_8014686C, sets bit 3 of the shared
 * mode halfword D_80146258 and dispatches D_80145024 & 0x7F: mode 1 requests
 * resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 0x8C) and mode 2 requests
 * resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 0x8B). Sub-state 3, once
 * g_ScenarioProgress reads 0xA, advances to 4, sets bit 0x31 of the flag word,
 * toggles bit 3 of the shared mode halfword and dispatches the same masked
 * mode: mode 1 requests resolveFrontSelection(0x4E, 0x220000, 0x720000, 0x8E) and mode
 * 2 requests resolveFrontSelection(0x4E, 0x220000, 0x720000, 0x8D). Sub-state 4, once
 * g_ScenarioProgress reads 4, advances to 5, sets bit 0 of the three shared
 * main-RAM bytes D_80144A13, D_80144CA3 and D_80144D47, and dispatches the same
 * masked mode: mode 1 runs dispatchSceneHandler(3) and mode 2 runs dispatchSceneHandler(2).
 * Sub-state 5, once the shared phase byte D_80143BB0 reads zero, stores 5 into
 * g_ScenarioProgress and advances to 6. Sub-state 6, once g_ScenarioProgress
 * reads 5, sets bit 0x32 of the flag word, runs the shared overlay release
 * helper releaseFrontendOverlay and clears scenarioWindowState, D_80146866, D_80146867,
 * D_80146875 and the shared primary state byte D_80146874. It takes no
 * arguments and returns nothing; the 0x18-byte frame keeps $ra and $s0 (the
 * loaded progress byte reused as the mode-1 compare value in sub-state 2)
 * across the calls. Its 808 bytes were written from the
 * `switch (D_80146875)` jump-table spelling of the exact sibling
 * audioStartAction23Phase (0x801F96E0) and the mode-dispatch, context-request
 * and release statement shapes of the exact siblings stateRequestContext2D
 * (0x801F8EB0) and stateRequestContext4E (0x801F9148), with this span's own
 * case set, progress constants, flag bits, cell addresses and context bundles
 * read from its bytes. The name records the evidenced mode-branched selector
 * context 0x4E dispatch that three of its sub-states perform.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateModeContext4E(void) {
  switch (D_80146875) {
  case 0:
    publishWorkBaseFront(0x91);
    D_80146875 = 1;
    break;
  case 1:
    D_80146875 = 2;
    switch (D_80145024 & 0x7F) {
    case 1:
      resolveFrontSelection(0x4E, 0x250000, 0xAE0000, 0x8A);
      break;
    case 2:
      resolveFrontSelection(0x4E, 0x250000, 0xAE0000, 0x89);
      break;
    }
    break;
  case 2:
    if (g_ScenarioProgress == 1) {
      D_80146875 = 3;
      setSharedFlagBit(D_8014686C, 0x30);
      D_80146258 |= 8;
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 0x8C);
        break;
      case 2:
        resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 0x8B);
        break;
      }
    }
    break;
  case 3:
    if (g_ScenarioProgress == 0xA) {
      D_80146875 = 4;
      setSharedFlagBit(D_8014686C, 0x31);
      D_80146258 ^= 8;
      switch (D_80145024 & 0x7F) {
      case 1:
        resolveFrontSelection(0x4E, 0x220000, 0x720000, 0x8E);
        break;
      case 2:
        resolveFrontSelection(0x4E, 0x220000, 0x720000, 0x8D);
        break;
      }
    }
    break;
  case 4:
    if (g_ScenarioProgress == 4) {
      u8* cell;
      D_80146875 = 5;
      cell = &D_80144A13;
      *cell |= 1;
      D_80144CA3 |= 1;
      D_80144D47 |= 1;
      switch (D_80145024 & 0x7F) {
      case 1:
        dispatchSceneHandler(3);
        break;
      case 2:
        dispatchSceneHandler(2);
        break;
      }
    }
    break;
  case 5:
    if (D_80143BB0 == 0) {
      g_ScenarioProgress = 5;
      D_80146875 = 6;
    }
    break;
  case 6:
    if (g_ScenarioProgress == 5) {
      setSharedFlagBit(D_8014686C, 0x32);
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
