#include "bof3/bof3.h"

typedef void (*Boss01316Handler)(void);

/* Overlay entrypoints this installer publishes. The first is the overlay's
 * state switch: it tests the 0x2 bit of battleStateFlags, stores 0x32 into the byte
 * at g_ScenarioProgress and then calls func_801DDED8 while the bit is set, and
 * otherwise stores 0x32 there, calls func_801DDF28 and writes 0x3 into the byte
 * at 0x80146255. The second clears the 0x40 flag of the battle records owned by
 * id 0 and id 1. The third returns a zero result, which the void slot type
 * drops. */
void setupBattleModeProgress(void);
void stateClearOwnerFlag(void);
s32  noopStub(void);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle
 * step loads and calls (jalr); 0x801463AC is the third slot of the same trio,
 * written by every boss overlay of this archive family. */
extern Boss01316Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss01316Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss01316Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* @source 0x800C200C
 * @behavior Publishes this overlay's handler trio into the shared hook slots:
 * the state switch setupBattleModeProgress
 * (tests the 0x2 bit of battleStateFlags and stores 0x32 into the byte at
 * g_ScenarioProgress, then calls func_801DDED8 while the bit is set and
 * otherwise calls func_801DDF28 and writes 0x3 into the byte at 0x80146255)
 * into 0x801463A4, the owner-record flag clearer
 * stateClearOwnerFlag into
 * 0x801463A8, and the zero-result accessor
 * noopStub into 0x801463AC; the accessor's s32 result is
 * dropped by the void slot type. Same trio shape as the sibling installers of
 * this archive family, which write the same three slots in the same order and
 * differ only in the published addresses. No in-payload caller: this function's
 * address appears in no other word of this payload and no jal reaches it, so
 * the main program reaches it through its overlay entry point.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishBattleHooksMode32(void) {
  battleFrontHookState =
      setupBattleModeProgress;
  battleFrontendHookState = stateClearOwnerFlag;
  D_801463AC = (Boss01316Handler)noopStub;
}
