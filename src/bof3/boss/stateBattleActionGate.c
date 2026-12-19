#include "bof3/bof3.h"

/* Shared battle mode byte the main program publishes at 0x801462EA: the battle
 * overlays of this archive family read it as the current mode, and the overlay
 * handlers test it against 0x10. */
extern u8 battleModeState; /* @source 0x801462EA @kind unknown */

/* Shared battle flag byte four above the battle flag halfword 0x801462E8; the
 * sibling lifts of this overlay test its bits 0x1, 0x2, 0x10 and 0x20 and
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

/* @source 0x800C1934
 * @behavior Entry 0 of the handler run at 0x800C2650 (word 30 of the
 * stepPayloadRow data row) that the byte-indexed dispatcher callIndexedHandler6
 * selects from. It gates two front-end action starts on the shared battle mode
 * byte 0x801462EA: only while that mode reads 0x10 does it load the shared
 * battle flag byte 0x801462ED. When bit 0x1 is set and bit 0x2 is clear it
 * stores 0 into 0x80146375, latches 2 into 0x8014864C, starts front-end action
 * 0x26 through startFrontendAction, then raises bit 0x2 of the flag byte. It then
 * reads the flag byte again and, while bit 0x10 is set and bit 0x20 clear,
 * stores 3 into 0x80146375, latches 2 into 0x8014864C, starts front-end action
 * 0x29 and raises bit 0x20. The second condition and its post-call store reach
 * the flag byte through the address the original materializes once into $s0
 * at 0x800C19A0, while the first block re-reads the symbol by absolute address
 * after its call. The 0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10. It
 * takes no arguments, returns nothing, and no jal in the payload names it, so
 * the dispatcher is its only caller.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateBattleActionGate(void) {
  u8 *flags;

  if (battleModeState == 0x10u) {
    if ((battlePhaseFlagState & 0x1u) != 0 && (battlePhaseFlagState & 0x2u) == 0) {
      battleActionModeState = 0;
      D_8014864C = 2;
      startFrontendAction(0x26);
      battlePhaseFlagState = (u8)(battlePhaseFlagState | 0x2u);
    }
    flags = &battlePhaseFlagState;
    if ((*flags & 0x10u) != 0) {
      if ((*flags & 0x20u) == 0) {
        battleActionModeState = 3;
        D_8014864C = 2;
        startFrontendAction(0x29);
        *flags = (u8)(*flags | 0x20u);
      }
    }
  }
}
