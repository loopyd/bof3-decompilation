#include "bof3/bof3.h"

typedef void (*Boss00216Handler)(void);

/* Overlay entrypoints this installer publishes. The first is the progress hook
 * at 0x800C1E7C, which tests the 0x6 mask of battleStateFlags and either calls
 * copyOwnerFieldsMode(0, enemyReserveRecordsTable, 0), stores 0x6D into
 * g_ScenarioProgress and 0x18 into frontSelectionState and then calls
 * initModeTuple510, or calls initModeTuple520. The second takes no argument and
 * forwards zero to func_800AC844. The third returns a zero result, which the
 * void slot type drops. */
void setupFlagOwnerFields(
    void);
void callOwnerRecordFlag(void);
s32 noopStub(void);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle
 * step loads and calls (jalr); 0x801463AC is the third slot of the same trio,
 * written by every boss overlay of this archive family. */
extern Boss00216Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss00216Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss00216Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* @source 0x800C1E3C
 * @behavior Publishes this overlay's handler trio into the shared hook slots
 * in slot order: the progress hook at 0x800C1E7C into 0x801463A4, the
 * zero-argument wrapper callOwnerRecordFlag into 0x801463A8,
 * and the zero-result accessor noopStub into
 * 0x801463AC, the last one through the void slot type. No payload word names
 * this function and no jal reaches it, so the main program enters it through
 * the overlay entry point, as it does the sibling installers 0x800C1B0C of
 * BIN/BOSS/BOSS052.EMI#16, 0x800C1D70 of BIN/BOSS/BOSS033.EMI#16 and
 * 0x800C1E50 of BIN/BOSS/BOSS001.EMI#13, which write the same three slots in
 * the same order.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishBattleHooksFlag(void) {
  battleFrontHookState =
      setupFlagOwnerFields;
  battleFrontendHookState = callOwnerRecordFlag;
  D_801463AC = (Boss00216Handler)noopStub;
}
