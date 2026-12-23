#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u16 D_80146258;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;
extern u8 D_80143BB0;
extern u8 D_80143F1F;

/* Shared front-end action dispatcher of the main executable. */
void startFrontendAction(u32 arg0);
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared scenario flag bit-clear helper of the main executable. */
void clearSharedFlagBit(u32 arg0, s32 arg1);
/* Shared scenario flag-word tester of the main executable. */
s32 testSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end startup helper of the main executable. */
void startFrontendSession(void);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801F82F4
 * @behavior Primary state 6 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * six-word absolute case table at 0x801F6CF4, bounded by sltiu against 6, so
 * sub-states 0 through 5 select a case and larger values return through the
 * single epilogue. Sub-state 0 runs the startup helper startFrontendSession, dispatches
 * action 0x30, arms the primary mode byte D_80143BB0 with 2 and advances to 1.
 * Sub-state 1, while that mode byte differs from 2, advances to 2 on progress
 * 0xBE and to 5 on progress 0xBF. Sub-state 2 clears progress, advances to 3,
 * seeds resolveFrontSelection(0xF, 0x110000, 0x3E0000, 0x88), writes 0x11 to
 * D_80143F1F and raises mode bit 0x80 of D_80146258. Sub-state 3 clears flag
 * 0x24 of D_8014686C, and when bit 7 is set clears flags 0x2B, 0x2C, 0x3E,
 * 0x35, 9, 0xA and 0xB and sets flag 0x34, then releases the overlay and clears
 * D_80146875 and D_80146874. Sub-state 4 is empty. Sub-state 5 releases the
 * overlay, clears progress, D_80146866, D_80146867, D_80146875 and D_80146874,
 * and stores 1 in scenarioWindowState when flag 0x3A of D_8014686C is set and 0
 * otherwise. It takes no arguments and returns nothing; its 0x18-byte frame
 * keeps only $ra. The span is a complete function with its own prologue and one
 * jr $ra, holds no byte-identical copy in the payload set, and was written
 * directly from the original instructions.
 * @status partial
 * @match 98.62
 * @residual The dispatch table loads reference 0x801F8538 instead of 0x801F6CF4.
 */
void runModeFlagRelease(void) {
  switch (D_80146875) {
  case 0:
    startFrontendSession();
    startFrontendAction(0x30);
    D_80143BB0 = 2;
    D_80146875 = 1;
    break;
  case 1: {
    u8 *progress;
    u8 *state;

    if (D_80143BB0 == 2) {
      break;
    }
    progress = &g_ScenarioProgress;
    if (*progress == 0xBE) {
      state = &D_80146875;
      *state = 2;
    }
    if (*progress == 0xBF) {
      D_80146875 = 5;
    }
    break;
  }
  case 2:
    g_ScenarioProgress = 0;
    D_80146875 = 3;
    resolveFrontSelection(0xF, 0x110000, 0x3E0000, 0x88);
    D_80143F1F = 0x11;
    D_80146258 |= 0x80;
    break;
  case 3:
    clearSharedFlagBit(D_8014686C, 0x24);
    if (testSharedFlagBit(D_8014686C, 7) != 0) {
      clearSharedFlagBit(D_8014686C, 0x2B);
      clearSharedFlagBit(D_8014686C, 0x2C);
      clearSharedFlagBit(D_8014686C, 0x3E);
      setSharedFlagBit(D_8014686C, 0x34);
      clearSharedFlagBit(D_8014686C, 0x35);
      clearSharedFlagBit(D_8014686C, 9);
      clearSharedFlagBit(D_8014686C, 0xA);
      clearSharedFlagBit(D_8014686C, 0xB);
    }
    releaseFrontendOverlay();
    D_80146875 = 0;
    D_80146874 = 0;
    break;
  case 4:
    break;
  case 5:
    releaseFrontendOverlay();
    g_ScenarioProgress = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    if (testSharedFlagBit(D_8014686C, 0x3A) == 0) {
      scenarioWindowState = 0;
    } else {
      scenarioWindowState = 1;
    }
    break;
  }
}
