#include "bof3/bof3.h"

typedef void (*Boss00413Handler)(void);

/* Overlay handlers this installer publishes. The first is the overlay state
 * switch: it tests the 0x1 bit of battleStateFlags and, while it is set, stores 7
 * into D_80146255, sets the 0x80 bit of D_80146325, calls func_801DDF28 and
 * stores 0x32 into D_80146875, and otherwise increments D_80146875 before
 * calling func_801DDF28. The second is the battle setup routine: it tests the
 * same bit, calls func_800AC844(4) and func_800AC844(5) on the set path, and on
 * the clear path runs func_800AC870(4, enemyReserveRecordsTable, 1), func_800AC754(4),
 * publishes and clears the 0x1F800044 work record through applyMainLookupRecord(0x5F)
 * and selectActiveWorkSequence(1), and copies the D_801EB688/D_801EB68A,
 * D_801EB7A0/D_801EB7A2 and D_801EB77C/D_801EB780/D_801EB784 fields into that
 * record. The third masks its argument with 0xFF, switches on values below 7
 * through the 0x800C1844 table and returns a zero result, which the void slot
 * type drops. */
void stateBattleModeSwitch3(void);
void setupOwner4PairRecord(void);
s32  dispatchHookMode3(u8);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle
 * step loads and calls (jalr); 0x801463AC is the third slot of the same trio,
 * written by every boss overlay of this archive family. */
extern Boss00413Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss00413Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss00413Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* @source 0x800C234C
 * @behavior Publishes this overlay handler trio into the shared hook slots:
 * the state switch stateBattleModeSwitch3 (tests the 0x1 bit of battleStateFlags and,
 * while it is set, stores 7 into D_80146255, sets the 0x80 bit of D_80146325,
 * calls func_801DDF28 and stores 0x32 into D_80146875, and otherwise increments
 * D_80146875 before calling func_801DDF28) into 0x801463A4, the setup routine
 * setupOwner4PairRecord (calls func_800AC844(4) and func_800AC844(5) on the set
 * path, and on the clear path func_800AC870(4, enemyReserveRecordsTable, 1), func_800AC754(4),
 * the 0x1F800044 work record publication through applyMainLookupRecord(0x5F) and
 * selectActiveWorkSequence(1), and the D_801EB688/D_801EB68A, D_801EB7A0/D_801EB7A2 and
 * D_801EB77C/D_801EB780/D_801EB784 record copies) into 0x801463A8, and the
 * byte-masked step dispatcher dispatchHookMode3 into 0x801463AC; that
 * dispatcher returns a zero result, which the void slot type drops. Same trio
 * shape as the other overlay installers of this target, which write the same
 * three slots in the same order. No in-payload caller: no jal and no pointer
 * word in the payload names this function, so the main program reaches it
 * through its overlay entry point.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishBattleHooks12(void) {
  battleFrontHookState = stateBattleModeSwitch3;
  battleFrontendHookState = setupOwner4PairRecord;
  D_801463AC = (Boss00413Handler)dispatchHookMode3;
}
