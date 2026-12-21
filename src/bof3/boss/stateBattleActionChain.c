#include "bof3/bof3.h"

/* Shared battle mode byte the main program publishes at 0x801462EA: the battle
 * overlays of this archive family read it as the current mode, and the overlay
 * handlers test it against 0x10. */
extern u8 battleModeIndex; /* @source 0x801462EA @kind unknown */

/* Shared battle flag byte four above the battle flag halfword 0x801462E8; the
 * sibling lifts of this overlay test its bits 0x1, 0x4, 0x8, 0x10 and 0x20 and
 * raise the bits they handle. */
extern u8 battlePhaseFlagState; /* @source 0x801462ED @kind unknown */

/* Shared byte the original stores 0 or 3 into before starting an action;
 * sibling lifts of this archive family treat it as the target mode byte and
 * its role is not established further here. */
extern u8 battleActionModeState; /* @source 0x80146375 @kind unknown */

/* Shared byte the main program latches to 2 before starting a front-end
 * action; the sibling lifts of this overlay store 2 here before every such
 * call. */
extern u8 D_8014864C; /* @source 0x8014864C @kind data */

/* Shared main-program front-end action helper at 0x80150224; its argument is
 * the action id. */
void startFrontendAction(s32 action); /* @source 0x80150224 */

/* @source 0x800C1B4C
 * @behavior Entry 0 of the handler run at 0x800C268C (word 45 of the
 * stepPayloadRow data row) that the byte-indexed dispatcher callIndexedTable268c
 * selects from. While the shared battle mode byte 0x801462EA reads 0x10 and
 * bit 0x1 of the shared battle flag byte 0x801462ED is set, it runs a chain of
 * up to three front-end action starts: while bit 0x4 is clear it stores 0 into
 * 0x80146375, latches 2 into 0x8014864C, starts action 0x25 through
 * startFrontendAction and raises bit 0x4; then while bit 0x8 is set and bit 0x10
 * clear it stores 0 into 0x80146375, latches 2 into 0x8014864C, starts action
 * 0x28 and raises bit 0x10; finally, while bit 0x20 is set, it stores 3 into
 * 0x80146375, latches 2 into 0x8014864C and starts action 0x2A without
 * changing the flag byte. Each later test observes the flag byte after the
 * previous block's call and store. The
 * 0x18-byte frame keeps only $ra at 0x10; it takes no arguments, returns
 * nothing, and no jal in the payload names it, so the dispatcher is its only
 * caller.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateBattleActionChain(void) {
  if (battleModeIndex == 0x10u) {
    if ((battlePhaseFlagState & 0x1u) != 0) {
      if ((battlePhaseFlagState & 0x4u) == 0) {
        battleActionModeState = 0;
        D_8014864C = 2;
        startFrontendAction(0x25);
        battlePhaseFlagState = (u8)(battlePhaseFlagState | 0x4u);
      }
      if ((battlePhaseFlagState & 0x8u) != 0) {
        if ((battlePhaseFlagState & 0x10u) == 0) {
          battleActionModeState = 0;
          D_8014864C = 2;
          startFrontendAction(0x28);
          battlePhaseFlagState = (u8)(battlePhaseFlagState | 0x10u);
        }
      }
      if ((battlePhaseFlagState & 0x20u) != 0) {
        battleActionModeState = 3;
        D_8014864C = 2;
        startFrontendAction(0x2Au);
      }
    }
  }
}
