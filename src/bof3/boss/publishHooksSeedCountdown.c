#include "bof3/bof3.h"

extern int rand(void);

typedef void (*Boss01316Handler)(void);

/* Overlay handlers this installer publishes. The first two take no arguments
 * and return nothing; the third ends with a zero result, which the void slot
 * type drops. */
void setupBattleSumApply(void);
void setupBattleOwnerRecords(void);
s32  dispatchBattleHookMode(u8 mode);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle step
 * loads and calls (jalr); 0x801463AC is the third slot of the same trio, written
 * by every boss overlay of this archive family. */
extern Boss01316Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss01316Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss01316Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* Jump table of the six switch bodies inside dispatchBattleHookMode: the function masks
 * its byte argument, rejects six and above, scales the value by four and jumps
 * through this run, so every entry is a block address inside that function and
 * the three equal words are the shared return block. */
extern void (*tableJumpTargets[])(void); /* @source 0x800C1804 @kind table */

/* Step countdown byte of this payload's own data run: the last word before the
 * run end at 0x800C26E4, zero in the payload. The dispatched handler
 * stateStepCountdownFire
 * tests it, stores one less, and takes its fire path when it is zero; the
 * published hook dispatchBattleHookMode tests it as a guard before its work
 * and clears it. */
extern u8 D_800C26E0; /* @source 0x800C26E0 @kind data */

/* @source 0x800C20D8
 * @behavior Publishes this overlay's handler trio into the shared hook slots:
 * setupBattleSumApply
 * (0x800C2348) into 0x801463A4, setupBattleOwnerRecords into 0x801463A8 and
 * dispatchBattleHookMode into 0x801463AC, then seeds the overlay step countdown byte at
 * 0x800C26E0 with 8 plus the low two bits of rand() (andi 0x2, addiu 8), so the
 * countdown starts at 8, 9 or 10. The 0x18-byte frame exists only to keep $ra
 * across the rand() call; the three slot stores carry their own
 * lui $at/%hi pair, and the byte store materialises its own base the same way.
 * Same trio shape as the sibling installer
 * publishBattleHooksMode32 of this target, which writes the
 * same three slots in the same order and differs in the published addresses and
 * in having no countdown seed. No in-payload caller: no word of this payload
 * holds 0x800C20D8 and no jal reaches it, so the main program reaches it
 * through its overlay entry point, and the countdown it seeds is the field the
 * dispatched handler
 * stateStepCountdownFire
 * decrements.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishHooksSeedCountdown(void) {
  battleFrontHookState = setupBattleSumApply;
  battleFrontendHookState = setupBattleOwnerRecords;
  D_801463AC = (Boss01316Handler)dispatchBattleHookMode;
  D_800C26E0 = (rand() & 2) + 8;
}
