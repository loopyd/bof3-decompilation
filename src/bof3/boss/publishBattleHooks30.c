#include "bof3/bof3.h"

typedef void (*Boss03516Handler)(void);

/* Overlay entrypoints this installer publishes. The first is the overlay's
 * alternate state switch: it tests the 0x2 bit of the byte at battleStateFlags and,
 * while it is set, stores 0x5 into the byte at D_80146875 and calls
 * func_801DDED8, and otherwise calls func_801DDF00. The second is an inert
 * handler that returns immediately. The third is the zero-result accessor. */
void initModeFlagBit(void);
void noopHandler8(void);
s32  noopStub(void);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle
 * step loads and calls (jalr); 0x801463AC is the third slot of the same trio,
 * written by every boss overlay of this archive family. */
extern Boss03516Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss03516Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss03516Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* @source 0x800C1C70
 * @behavior Publishes this overlay's second handler trio into the shared hook
 * slots: initModeFlagBit (alternate state switch: tests the 0x2 bit of the byte
 * at battleStateFlags and, while it is set, stores 0x5 into the byte at D_80146875
 * and calls func_801DDED8, and otherwise calls func_801DDF00) into 0x801463A4,
 * the inert handler noopHandler8 into 0x801463A8, and the
 * zero-result accessor noopStub into 0x801463AC; the
 * accessor is stored through the slot type, so its s32 result is never
 * consumed. Same trio shape and statement order as the sibling installer
 * publishBattleHooks35, which writes the same three slots
 * for this overlay's first trio; only the three published addresses differ. No
 * in-payload caller: neither this function's address nor the three published
 * addresses appear as a word of this payload and no jal reaches it, so the main
 * program reaches it through its overlay entry point.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishBattleHooks30(void) {
  battleFrontHookState = initModeFlagBit;
  battleFrontendHookState = noopHandler8;
  D_801463AC = (Boss03516Handler)noopStub;
}
