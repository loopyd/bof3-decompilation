#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u8 frontSideRouteState;
extern u16 D_80146258;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146867;
extern u8 D_80146874;
extern u8 D_80146875;

/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end action helper of the main executable. */
void func_8015D404(u32 arg0, s32 arg1);
/* Shared front-end cue queue of the main executable. */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801FAA68
 * @behavior Primary state 0x12 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * eight-word absolute case table at 0x801F6F84, bounded by sltiu against 8, so
 * sub-states 0 through 7 select a case and larger values return through the
 * single epilogue. Sub-state 0 stores 1 in g_ScenarioProgress and advances to 1.
 * Sub-state 1, on progress 2, sets flag 0x1A of D_8014686C, runs
 * func_801BE1B0(2) and advances to 2. Sub-state 2, on progress 4, clears
 * scenarioWindowState and D_80146867, releases the overlay and returns D_80146875 and
 * D_80146874 to zero. Sub-states 3 and 4 are empty. Sub-state 5 advances to 6,
 * raises mode bit 8 of D_80146258, runs func_8015D404(0, 0), stores 1 in
 * D_80146866 and seeds resolveFrontSelection(0xD, 0x60000, 0x540000, 0x83).
 * Sub-state 6, on progress 0x11, sets flags 0x1C, 0x38 and 0x1B of D_8014686C,
 * advances to 7, clears scenarioWindowState, D_80146866 and D_80146867, toggles mode bit
 * 8 of D_80146258 and releases the overlay. Sub-state 7, when frontSideRouteState is
 * clear, queues activateFrontendSelection(0x10, 0x64, 8), clears progress and returns
 * D_80146875 and D_80146874 to zero. It takes no arguments and returns nothing;
 * its 0x18-byte frame keeps only $ra. The span is a complete function with its
 * own prologue and one jr $ra, holds no byte-identical copy in the payload set,
 * and was written directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runProgressModeRelease(void) {
  switch (D_80146875) {
  case 0:
    g_ScenarioProgress = 1;
    D_80146875 = 1;
    break;
  case 1:
    if (g_ScenarioProgress == 2) {
      setSharedFlagBit(D_8014686C, 0x1A);
      func_801BE1B0(2);
      D_80146875 = 2;
    }
    break;
  case 2:
    if (g_ScenarioProgress == 4) {
      scenarioWindowState = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 3:
  case 4:
    break;
  case 5:
    D_80146875 = 6;
    D_80146258 |= 8;
    func_8015D404(0, 0);
    D_80146866 = 1;
    resolveFrontSelection(0xD, 0x60000, 0x540000, 0x83);
    break;
  case 6:
    if (g_ScenarioProgress == 0x11) {
      setSharedFlagBit(D_8014686C, 0x1C);
      setSharedFlagBit(D_8014686C, 0x38);
      setSharedFlagBit(D_8014686C, 0x1B);
      D_80146875 = 7;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146258 ^= 8;
      releaseFrontendOverlay();
    }
    break;
  case 7:
    if (frontSideRouteState == 0) {
      activateFrontendSelection(0x10, 0x64, 8);
      g_ScenarioProgress = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
