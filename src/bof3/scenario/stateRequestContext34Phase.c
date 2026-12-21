#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
/* @source 0x80146258 @kind data */
extern u16 D_80146258;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;

void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);
void func_801BE1B0(u32 arg0);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void func_801C601C(u32 arg0);
void func_801C7A54(s32 arg0);

/* @source 0x801F8564
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over twenty-two values through the overlay-local jump table
 * at 0x801F6C3C (payload offset 0x3C), where values 4-6 and 10-19 fall to the
 * shared epilogue untouched. Sub-state 0 sets D_80146866 to 2, advances to 1,
 * requests the shared selector context bundle
 * resolveFrontSelection(0x34, 0x3E0000, 0x270000, 0x84) and stores 0xFF in the shared
 * cue byte D_80143F1F. Sub-state 1, once g_ScenarioProgress reads 3, calls
 * func_801C601C(0) and advances to 2. Sub-state 2, once g_ScenarioProgress
 * reads 0xD, calls func_801BFE34(0x3E0000, 0x200000, 0x11) and advances to 3.
 * Sub-state 3, once g_ScenarioProgress reads 0xF, calls func_801C7A54(0x11)
 * and advances to 7. Sub-state 7, once g_ScenarioProgress reads 0x14, calls
 * func_801BE1B0(0) and advances to 8. Sub-state 8, once g_ScenarioProgress
 * reads 0x16, sets D_80146866 to 3, advances to 9, sets bit 5 of the shared
 * flag word D_8014686C, requests the shared selector context bundle
 * resolveFrontSelection(0x34, 0x850000, 0xF0000, 0x85) and stores 0x3B in D_80143F1F.
 * Sub-state 9, once g_ScenarioProgress reads 8, sets bit 0x20 of the shared mode
 * halfword D_80146258, sets bit 6 of the flag word, runs the shared overlay
 * release helper releaseFrontendOverlay and clears scenarioWindowState, D_80146866, D_80146875
 * and the shared primary state byte D_80146874 to 5. Sub-state 20 starts audio
 * action 0xB, latches the shared phase byte D_80143BB0 to 2 and advances to
 * 0x15. Sub-state 21, once D_80143BB0 reads anything other than 2, runs the
 * release helper, clears g_ScenarioProgress, D_80146866, D_80146875 and sets
 * D_80146874 to 5. It takes no arguments and returns nothing; the 0x18-byte
 * frame only keeps $ra across the calls, and the three-store clear tail is
 * shared by sub-states 9 and 21. Its 608 bytes were written from the
 * `switch (D_80146875)` jump-table spelling of the exact sibling
 * audioStartAction23Phase (0x801F96E0) and the progress-gated, context-request
 * and release statement shapes of the exact siblings stateFrontMode0D
 * (0x801F8CAC) and stateRequestContext4E (0x801F9148), with this span's own
 * case set, progress constants, flag bits, context bundles and action id read
 * from its bytes. The name records the evidenced selector context 0x34 bundle
 * that opens the handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRequestContext34Phase(void) {
  switch (D_80146875) {
  case 0:
    D_80146866 = 2;
    D_80146875 = 1;
    resolveFrontSelection(0x34, 0x3E0000, 0x270000, 0x84);
    D_80143F1F = 0xFF;
    break;
  case 1:
    if (g_ScenarioProgress == 3) {
      func_801C601C(0);
      D_80146875 = 2;
    }
    break;
  case 2:
    if (g_ScenarioProgress == 0xD) {
      func_801BFE34(0x3E0000, 0x200000, 0x11);
      D_80146875 = 3;
    }
    break;
  case 3:
    if (g_ScenarioProgress == 0xF) {
      func_801C7A54(0x11);
      D_80146875 = 7;
    }
    break;
  case 7:
    if (g_ScenarioProgress == 0x14) {
      func_801BE1B0(0);
      D_80146875 = 8;
    }
    break;
  case 8:
    if (g_ScenarioProgress == 0x16) {
      D_80146866 = 3;
      D_80146875 = 9;
      setSharedFlagBit(D_8014686C, 5);
      resolveFrontSelection(0x34, 0x850000, 0xF0000, 0x85);
      D_80143F1F = 0x3B;
    }
    break;
  case 9:
    if (g_ScenarioProgress == 8) {
      D_80146258 |= 0x20;
      setSharedFlagBit(D_8014686C, 6);
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146875 = 0;
      D_80146874 = 5;
    }
    break;
  case 20:
    startFrontendAction(0xB);
    D_80143BB0 = 2;
    D_80146875 = 0x15;
    break;
  case 21:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      g_ScenarioProgress = 0;
      D_80146866 = 0;
      D_80146875 = 0;
      D_80146874 = 5;
    }
    break;
  }
}
