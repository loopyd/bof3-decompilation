#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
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
/* Shared main-RAM decision halfword whose bit 1 gates sub-states 0, 1 and 15. */
extern u16 D_801490A4;

void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);

/* @source 0x801F9384
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over nineteen values through the overlay-local jump table at
 * 0x801F6D7C (payload offset 0x17C), where values 7-14 and 16 fall to the shared
 * epilogue untouched. Sub-state 0, once bit 1 of the shared decision halfword
 * D_801490A4 is set, dispatches D_80145024 & 0x7F: mode 1 advances the sub-state
 * to 0xF and mode 2 advances it to 1. Sub-state 1, once D_801490A4 bit 1 is
 * set, starts audio action 0x20 through startFrontendAction, latches the shared phase
 * byte D_80143BB0 to 2 and advances the sub-state to 2. Sub-state 2, once
 * D_80143BB0 reads anything other than 2, advances the sub-state to 3.
 * Sub-state 3 tests g_ScenarioProgress: value 0x2B takes the shared arm that
 * stores 0x2D into g_ScenarioProgress and advances the sub-state to 4 while
 * D_80143BB0 differs from 2; value 0x2C stores 0x32 into g_ScenarioProgress and
 * advances the sub-state to 5 while D_80143BB0 differs from 2. Sub-state 4, when
 * g_ScenarioProgress reads 0x2E and D_80143BB0 differs from 2, clears
 * g_ScenarioProgress, scenarioWindowState, D_80146866 and D_80146867, runs the shared
 * overlay release helper releaseFrontendOverlay and clears the sub-state byte D_80146875
 * and the shared primary state byte D_80146874. Sub-state 5, when
 * g_ScenarioProgress reads 0x33 and D_80143BB0 differs from 2, sets D_80146866
 * and the sub-state byte to 6, sets bits 0x17 and clears bit 0x16 of the shared
 * flag word D_8014686C, and requests resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 3).
 * Sub-state 6, when g_ScenarioProgress reads 2, runs the same clear-release tail
 * as sub-state 4 without clearing g_ScenarioProgress. Sub-state 15, once
 * D_801490A4 bit 1 is set, starts audio action 0x1F through startFrontendAction,
 * latches D_80143BB0 to 2 and advances the sub-state to 0x11. Sub-state 17 tests
 * g_ScenarioProgress: value 0x2B takes the shared arm (0x2D and sub-state 4)
 * while D_80143BB0 differs from 2, and value 0x2C stores 0x32 into
 * g_ScenarioProgress and advances the sub-state to 0x12 while D_80143BB0
 * differs from 2. Sub-state 18, when g_ScenarioProgress reads 0x33 and
 * D_80143BB0 differs from 2, stores 5 into D_80146866 and 6 into the sub-state
 * byte, sets bit 0x16 and clears bit 0x17 of the shared flag word, and requests
 * the same resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 3) bundle. It takes no
 * arguments and returns nothing; the 0x18-byte frame only keeps $ra across the
 * calls, the release tail is shared by sub-states 4 and 6, the 0x2B arm is
 * shared by sub-states 3 and 17, and the flag-clear and context-request tail is
 * shared by sub-states 5 and 18. Its 860 bytes were written from the
 * `switch (D_80146875)` jump-table spelling of the exact sibling
 * audioStartAction23Phase (0x801F96E0) and the decision-halfword, mode-dispatch,
 * job-pointer and shared-tail statement shapes of the exact siblings
 * stateRequestContext2D (0x801F8EB0) and stateModeContext4E
 * (0x801FC380), with this span's own case set, progress constants, flag bits,
 * context bundle and audio action ids read from its bytes. The name records the
 * evidenced audio action 0x20 start that sub-state 1 performs.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioStartAction20Phase(void) {
  switch (D_80146875) {
  case 0:
    if ((D_801490A4 & 2) != 0) {
      switch (D_80145024 & 0x7F) {
      case 1:
        D_80146875 = 0xF;
        break;
      case 2:
        D_80146875 = 1;
        break;
      }
    }
    break;
  case 1:
    if ((D_801490A4 & 2) != 0) {
      startFrontendAction(0x20);
      D_80143BB0 = 2;
      D_80146875 = 2;
    }
    break;
  case 2:
    if (D_80143BB0 != 2) {
      D_80146875 = 3;
    }
    break;
  case 3: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 0x2B) {
      if (D_80143BB0 != 2) {
        *progress = 0x2D;
        D_80146875 = 4;
      }
    } else if (*progress == 0x2C) {
      if (D_80143BB0 != 2) {
        *progress = 0x32;
        D_80146875 = 5;
      }
    }
    break;
  }
  case 4: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 0x2E && D_80143BB0 != 2) {
      *progress = 0;
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 5:
    if (g_ScenarioProgress == 0x33 && D_80143BB0 != 2) {
      D_80146866 = 6;
      D_80146875 = 6;
      setSharedFlagBit(D_8014686C, 0x17);
      clearSharedFlagBit(D_8014686C, 0x16);
      resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 3);
    }
    break;
  case 6:
    if (g_ScenarioProgress == 2) {
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 15:
    if ((D_801490A4 & 2) != 0) {
      startFrontendAction(0x1F);
      D_80143BB0 = 2;
      D_80146875 = 0x11;
    }
    break;
  case 17: {
    u8* progress = &g_ScenarioProgress;
    if (*progress == 0x2B) {
      if (D_80143BB0 != 2) {
        *progress = 0x2D;
        D_80146875 = 4;
      }
    } else if (*progress == 0x2C) {
      if (D_80143BB0 != 2) {
        *progress = 0x32;
        D_80146875 = 0x12;
      }
    }
    break;
  }
  case 18:
    if (g_ScenarioProgress == 0x33 && D_80143BB0 != 2) {
      D_80146866 = 5;
      D_80146875 = 6;
      setSharedFlagBit(D_8014686C, 0x16);
      clearSharedFlagBit(D_8014686C, 0x17);
      resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 3);
    }
    break;
  }
}
