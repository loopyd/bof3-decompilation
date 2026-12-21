#include "bof3/bof3.h"

/* @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;
/* @source 0x8014686C @kind unknown */
extern u32 D_8014686C;
/* @source 0x80146874 @kind unknown */
extern s8 D_80146874;
/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;

void startFrontendSession(void); /* @source 0x8015C088 */
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */

/* @source 0x801FD234
 * @behavior Word 13, the last pointer word of the overlay-local per-record
 * callback table D_801FE42C (0x801FE42C, word at 0x801FE460), reached only
 * through dispatchRecordCallback (0x801FCDD0) as
 * (record, D_8014686C); it reads neither argument and no in-image jal targets
 * the address. It runs the shared front-end startup helper startFrontendSession
 * (0x8015C088), clears the shared progress byte g_ScenarioProgress (0x80146864)
 * and the shared byte scenarioWindowState (0x80146865) in that order, then takes the
 * two-stage wait testSharedFlagBit (0x8015B5D4) on the shared scenario flag word
 * D_8014686C (0x8014686C, read with lui/lw into $a0) for flag 0x23, which is
 * materialised in the jal delay slot. A zero wait result arms sub-state 0x0A and
 * a non-zero one arms 0x14; that selected value is stored once in the shared
 * sub-state byte D_80146875 (0x80146875), and the function then requests primary
 * scene state 0x10 in the shared state byte D_80146874 (0x80146874). Takes no
 * arguments and returns nothing. Its 0x18-byte frame only keeps $ra across the
 * two calls, the flag-word load is scheduled above the two clearing byte stores,
 * and each byte store materialises the 0x8014 page in $at on its own. The
 * preceding table word func_801FD1C8 (0x801FD1C8) keeps the same clear-then-wait
 * shape with flag 0x22 but stores zero for the zero-return arm instead of
 * selecting a sub-state, so it is shape evidence and not clone proof; 28 of its
 * 96 bytes differ.
 * @status exact
 * @match 100.00
 * @residual none
 */
/* Matching note: the wait result binds to the sub-state local, so the selected
 * value is defined in $v0, the register the call already returned it in. Testing
 * the call directly in the `if` instead left the value in $v1 and let the 0x10
 * store constant hoist above the D_80146875 store (20/24 at the same 96 bytes);
 * the `== 0` arm order keeps `bnez` and the 0x14 value in its delay slot. */
void stateProgressWaitPrimary(void) {
  s32 substate;

  startFrontendSession();
  g_ScenarioProgress = 0;
  scenarioWindowState = 0;
  substate = testSharedFlagBit(D_8014686C, 0x23);
  if (substate == 0) {
    substate = 0x0A;
  } else {
    substate = 0x14;
  }
  D_80146875 = substate;
  D_80146874 = 0x10;
}
