#include "bof3/bof3.h"

/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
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
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);

/* @source 0x801F9148
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's thirty-two-word primary-state handler table at 0x801FD5E8): it
 * switches on the shared sub-state byte D_80146875. In sub-state 0 it advances
 * to 1 once g_ScenarioProgress reads 0x23. In sub-state 1, once g_ScenarioProgress
 * reads 0x23, it sets bit 0x18 of the shared flag word D_8014686C, advances the
 * sub-state to 4, and then, independently, while bit 0x17 of that word is clear
 * sets D_80146866 to 4, requests selector context bundle
 * resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 3) and stores 0xFF in the shared cue
 * byte D_80143F1F, and while bit 0x16 is clear sets D_80146866 to 1, requests
 * the same context bundle with kind 0x83 and stores 0xFF in D_80143F1F again.
 * In sub-state 4, once g_ScenarioProgress reads 3, it sets bit 0x19, bit 0x14 and
 * bit 0x1A of D_8014686C in that order, clears scenarioWindowState, D_80146866 and
 * D_80146867, runs the shared overlay release helper releaseFrontendOverlay and clears
 * the sub-state byte D_80146875 and the shared primary state byte D_80146874.
 * Every other sub-state value leaves the state untouched. It takes no arguments
 * and returns nothing; the 0x20-byte frame keeps $ra, $s0 (the address of
 * D_80146875) and $s1 (the constant 4 shared by the sub-state store and the
 * D_80146866 publication) across the calls. Its 420 bytes were written from the
 * `u8 *state = &D_80146875` switch spelling of the exact sibling
 * audioStartAction5Phase (0x801F8430) together with the flag-bit and
 * release-tail spelling of stateFlagClearProgress (0x801FCB1C), with this
 * span's own bit indices, context 0x4E bundle, kind values and clear tail read
 * from its own bytes. The name records the evidenced context-0x4E request that
 * distinguishes this handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRequestContext4E(void) {
  u8* state = &D_80146875;

  switch (*state) {
  case 0:
    if (g_ScenarioProgress == 0x23) {
      *state = 1;
    }
    break;
  case 1:
    if (g_ScenarioProgress == 0x23) {
      *state = 4;
      setSharedFlagBit(D_8014686C, 0x18);
      if (testSharedFlagBit(D_8014686C, 0x17) == 0) {
        D_80146866 = 4;
        resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 3);
        D_80143F1F = 0xFF;
      }
      if (testSharedFlagBit(D_8014686C, 0x16) == 0) {
        D_80146866 = 1;
        resolveFrontSelection(0x4E, 0x270000, 0xAD0000, 0x83);
        D_80143F1F = 0xFF;
      }
    }
    break;
  case 4:
    if (g_ScenarioProgress == 3) {
      setSharedFlagBit(D_8014686C, 0x19);
      setSharedFlagBit(D_8014686C, 0x14);
      setSharedFlagBit(D_8014686C, 0x1A);
      scenarioWindowState = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      releaseFrontendOverlay();
      *state = 0;
      D_80146874 = 0;
    }
    break;
  }
}
