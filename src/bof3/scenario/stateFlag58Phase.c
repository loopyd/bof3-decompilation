#include "bof3/bof3.h"

/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* Shared main-RAM decision halfword whose bit 1 gates sub-state 0. */
extern u16 D_801490A4;

void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_801BE1B0(u32 arg0);
void func_801C601C(u32 arg0);

/* @source 0x801FC6A8
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's thirty-two-word primary-state handler table at 0x801FD5E8): it
 * switches on the shared sub-state byte D_80146875. In sub-state 0, once bit 1
 * of the shared decision halfword D_801490A4 is set, it stores 1 into
 * g_ScenarioProgress, sets bit 0x3A of the shared flag word D_8014686C through
 * setSharedFlagBit, calls the shared helpers func_801BE1B0(3) and
 * func_801C601C(0), and advances the sub-state to 1. In sub-state 1, once
 * g_ScenarioProgress reads 0x1C, it clears bit 0x3A through clearSharedFlagBit, runs
 * the shared overlay release helper releaseFrontendOverlay, returns the sub-state to 0
 * and clears the shared primary state byte D_80146874. Every other sub-state
 * value leaves the state untouched. It takes no arguments and returns nothing;
 * the 0x20-byte frame keeps $ra, $s0 (the constant 1 shared by the
 * g_ScenarioProgress and sub-state stores) and $s1 (the address of D_80146875)
 * across the calls. Its 208 bytes were written from the `u8 *state =
 * &D_80146875` switch spelling of the exact sibling stateSelectorContextBank
 * (0x801F841C) together with the decision-halfword gate of
 * queueCompletionSubstatesPublishing and the clear tail of stateFlagClearProgress
 * (0x801FCB1C), with this span's own decision bit 1, flag bit 0x3A, progress
 * constants and helper arguments read from its bytes. The name records the
 * evidenced flag-0x3A arming and clearing that the two sub-states perform.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlag58Phase(void) {
  u8* state = &D_80146875;

  switch (*state) {
  case 0:
    if ((D_801490A4 & 2) != 0) {
      g_ScenarioProgress = 1;
      setSharedFlagBit(D_8014686C, 0x3A);
      func_801BE1B0(3);
      func_801C601C(0);
      *state = 1;
    }
    break;
  case 1:
    if (g_ScenarioProgress == 0x1C) {
      clearSharedFlagBit(D_8014686C, 0x3A);
      releaseFrontendOverlay();
      *state = 0;
      D_80146874 = 0;
    }
    break;
  }
}
