#include "bof3/bof3.h"

/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
/* @source 0x80146258 @kind data */
extern u16 D_80146258;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;

void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);
void func_801C1E3C(s32 arg0);
void func_801C601C(u32 arg0);
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */

/* @source 0x801F8EB0
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over thirteen values through the overlay-local jump table at
 * 0x801F6D44 (payload offset 0x144), where values 4-9 fall to the shared
 * epilogue untouched. Sub-state 0 runs activateFrontendSelection(1, 0x64, 8) and advances
 * to 1. Sub-state 1, once g_ScenarioProgress reads 5, stores 6 into
 * g_ScenarioProgress and advances the sub-state to 2, then falls into
 * sub-state 2. Sub-state 2, once g_ScenarioProgress reads 8, advances the
 * sub-state to 3, sets bit 0x10 of the shared flag word D_8014686C, requests
 * the shared selector context bundle
 * resolveFrontSelection(0x2D, 0x3C0000, 0x2E0000, 0x83) and stores 1 in the shared cue
 * byte D_80143F1F. Sub-state 3 runs func_801C601C(3) and advances to 0xA.
 * Sub-state 10, once g_ScenarioProgress reads 0xC, advances the sub-state to
 * 0xB, stores 0x14 into g_ScenarioProgress, sets bit 0x11 of the shared flag
 * word, sets bit 3 of the shared mode halfword D_80146258 and requests the
 * shared selector context bundle resolveFrontSelection(0x32, 0x80000, 0x260000, 0x80).
 * Sub-state 11, once g_ScenarioProgress reads 0x1C, runs func_801C601C(0) and
 * advances to 0xC. Sub-state 12, once g_ScenarioProgress reads 0x1D, toggles
 * bit 3 of the shared mode halfword D_80146258, sets bit 0x12 of the shared
 * flag word and then switches on D_80145024 & 0x7F: mode 1 clears D_80146866,
 * sets bit 0x13 of the flag word and requests
 * resolveFrontSelection(0x4E, 0x240000, 0xAD0000, 0x80); mode 2 stores 2 into
 * D_80146866, sets bit 0x13, runs func_801C1E3C(3) and requests
 * resolveFrontSelection(0x4E, 0x240000, 0xAD0000, 3); mode 6 stores 3 into D_80146866,
 * sets bit 0x13, runs func_801C1E3C(3) and requests the same kind-3 bundle; each
 * recognised mode ends by storing 0xFF in the shared cue byte D_80143F1F and
 * every other mode leaves the state untouched. It takes no arguments and
 * returns nothing; the 0x18-byte frame only keeps $ra across the calls, the
 * mode-2 and mode-6 tails are shared by the original code, and the cue-byte
 * store tail is shared with sub-state 2. Its 664 bytes were written from the
 * `switch (D_80146875)` jump-table spelling of the exact sibling
 * audioStartAction23Phase (0x801F96E0) and the mode-dispatch, context-request
 * and release statement shapes of the exact siblings stateFrontMode0D
 * (0x801F8CAC) and stateRequestContext34Phase (0x801F8564), with this span's
 * own case set, progress constants, flag bits, context bundles and mode
 * switch read from its bytes. The name records the evidenced selector context
 * 0x2D bundle that sub-state 2 requests.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRequestContext2D(void) {
  switch (D_80146875) {
  case 0:
    activateFrontendSelection(1, 0x64, 8);
    D_80146875 = 1;
    break;
  case 1: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 5) {
      *progress = 6;
      D_80146875 = 2;
    }
  }
  case 2:
    if (g_ScenarioProgress == 8) {
      D_80146875 = 3;
      setSharedFlagBit(D_8014686C, 0x10);
      resolveFrontSelection(0x2D, 0x3C0000, 0x2E0000, 0x83);
      D_80143F1F = 1;
    }
    break;
  case 3:
    func_801C601C(3);
    D_80146875 = 0xA;
    break;
  case 10: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 0xC) {
      D_80146875 = 0xB;
      *progress = 0x14;
      setSharedFlagBit(D_8014686C, 0x11);
      D_80146258 |= 8;
      resolveFrontSelection(0x32, 0x80000, 0x260000, 0x80);
    }
    break;
  }
  case 11:
    if (g_ScenarioProgress == 0x1C) {
      func_801C601C(0);
      D_80146875 = 0xC;
    }
    break;
  case 12:
    if (g_ScenarioProgress == 0x1D) {
      D_80146258 ^= 8;
      setSharedFlagBit(D_8014686C, 0x12);
      switch (D_80145024 & 0x7F) {
      case 1:
        D_80146866 = 0;
        setSharedFlagBit(D_8014686C, 0x13);
        resolveFrontSelection(0x4E, 0x240000, 0xAD0000, 0x80);
        D_80143F1F = 0xFF;
        break;
      case 2:
        D_80146866 = 2;
        setSharedFlagBit(D_8014686C, 0x13);
        func_801C1E3C(3);
        resolveFrontSelection(0x4E, 0x240000, 0xAD0000, 3);
        D_80143F1F = 0xFF;
        break;
      case 6:
        D_80146866 = 3;
        setSharedFlagBit(D_8014686C, 0x13);
        func_801C1E3C(3);
        resolveFrontSelection(0x4E, 0x240000, 0xAD0000, 3);
        D_80143F1F = 0xFF;
        break;
      }
    }
    break;
  }
}
